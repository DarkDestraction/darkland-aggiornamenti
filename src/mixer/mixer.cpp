// SPDX-License-Identifier: GPL-3.0-only
//
// DarkLand Mixer - motore audio
//
// Un solo nodo PipeWire ("darkland.mixer") con 8 ingressi e 8 uscite stereo.
// Il programma ha due volti:
//   darkland-mixer --motore      il motore, tenuto acceso da systemd
//   darkland-mixer <comando>     il client, che parla col motore via socket
//
// Ingressi (strip): 1..5 dispositivi veri, poi input, aux, vaio3 (cavi virtuali)
// Uscite   (bus)  : a1..a5 dispositivi veri, b1..b3 microfoni virtuali

#include <arpa/inet.h>
#include <errno.h>
#include <ifaddrs.h>
#include <math.h>
#include <net/if.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <fstream>
#include <initializer_list>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <pipewire/extensions/metadata.h>
#include <pipewire/filter.h>
#include <pipewire/impl.h>
#include <pipewire/pipewire.h>
#include <spa/param/props.h>
#include <spa/pod/builder.h>
#include <spa/pod/iter.h>

// Indirizzo dei flussi VBAN d'esempio nelle impostazioni di fabbrica.
// Si cambia in compilazione: make VBAN_IP=192.168.1.10
#ifndef VBAN_IP
#define VBAN_IP "127.100.10.1"
#endif

using std::string;

// ---------------------------------------------------------------- costanti

static constexpr int STRIPS = 8, BUSES = 8;
static constexpr uint32_t MAX_FRAMES = 8192;
static constexpr float GAIN_MIN = -60.0f, GAIN_MAX = 12.0f;

static const char *const SN[STRIPS] = {"1", "2", "3", "4", "5", "input", "aux", "vaio3"};
static const char *const BN[BUSES] = {"a1", "a2", "a3", "a4", "a5", "b1", "b2", "b3"};
static const char *const BP[BUSES] = {"A1", "A2", "A3", "A4", "A5", "B1", "B2", "B3"};

// ---------------------------------------------------------------- canali

struct Port_ { void *l = nullptr, *r = nullptr; };

struct Strip {
    std::atomic<float> gain{0}, peak[2]{};
    std::atomic<bool> mute{false}, solo{false}, mono{false};
    std::atomic<bool> to[BUSES]{};
    string dev = "nessuno";
    Port_ port;
};

struct Bus {
    std::atomic<float> gain{0}, peak[2]{};
    std::atomic<bool> mute{false}, mono{false};
    string dev = "nessuno";
    Port_ port;
};

static Strip strips[STRIPS];
static Bus buses[BUSES];

// Solo del filo audio: guadagni correnti (per le rampe) e somme dei bus.
static float cur[STRIPS][BUSES];
static float mix_buf[BUSES][2][MAX_FRAMES];

static float hold[STRIPS + BUSES];      // picco massimo dall'ultimo "picchi"

// ---------------------------------------------------------------- PipeWire

struct Node { string name, cls, desc, serial; };
struct Port { uint32_t node = 0; string name; bool out = false; };

// Un programma che sta suonando.
struct App {
    pw_proxy *proxy = nullptr;
    spa_hook hook{};
    string name, icon;
    float vol[64] = {1.0f};
    uint32_t channels = 0;
    bool mute = false;
};

using Pair = std::pair<uint32_t, uint32_t>;     // porta di uscita, porta di ingresso

static pw_main_loop *mainloop;
static pw_loop *loop;
static pw_core *core;
static pw_registry *registry;
static pw_filter *filter;
static pw_proxy *metadata;
static uint32_t metadata_id;
static spa_source *timer;
static int exit_code;

static std::map<uint32_t, Node> nodes;
static std::map<uint32_t, Port> ports;
static std::map<uint32_t, Pair> links;          // tutti i collegamenti del sistema
static std::map<Pair, pw_proxy *> made;         // quelli creati da noi
static std::map<uint32_t, App *> apps;

// ---------------------------------------------------------------- utilita'

static bool starts(const string &s, const char *prefix) { return s.rfind(prefix, 0) == 0; }

static const char *yes(bool b) { return b ? "true" : "false"; }
static const char *si(bool b) { return b ? "si" : "no"; }

static float db_gain(float db) { return db <= GAIN_MIN ? 0.0f : powf(10.0f, db / 20.0f); }

static void rtrim(string &s)
{
    while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
}

static string quoted(const string &s)
{
    string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if ((unsigned char)c > 0x1f) o += c;
    }
    return o + "\"";
}

static sockaddr_un address()
{
    sockaddr_un a{};
    a.sun_family = AF_UNIX;
    const char *dir = getenv("XDG_RUNTIME_DIR");
    string p = string(dir ? dir : "/tmp") + "/darkland-mixer.sock";
    strncpy(a.sun_path, p.c_str(), sizeof(a.sun_path) - 1);
    return a;
}

static string config_file(const char *name)
{
    const char *cfg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    string dir = cfg && *cfg ? string(cfg) : string(home ? home : "/tmp") + "/.config";
    mkdir(dir.c_str(), 0700);
    dir += "/darkland-mixer";
    mkdir(dir.c_str(), 0700);
    return dir + "/" + name;
}

static int strip_index(string s)
{
    if (s == "cable") s = "1";
    if (s == "mic") s = "2";
    for (int i = 0; i < STRIPS; i++)
        if (s == SN[i]) return i;
    return -1;
}

static int bus_index(const string &s)
{
    for (int i = 0; i < BUSES; i++)
        if (s == BN[i] || s == BP[i]) return i;
    return -1;
}

static void set_timer(spa_source *t, long nsec)
{
    timespec v{0, nsec};
    pw_loop_update_timer(loop, t, &v, nullptr, false);
}

// I collegamenti si rifanno tutti insieme, poco dopo l'ultima novita'.
static void arm_timer() { set_timer(timer, 150000000); }

// ---------------------------------------------------------------- VBAN
//
// Audio in rete, compatibile con VoiceMeeter. In invio i pacchetti li fa un
// filo a parte, che legge da un anello per bus; la ricezione la fa il modulo
// vban-recv di PipeWire.

namespace vban {

static constexpr uint32_t RING = 16384;         // fotogrammi, potenza di 2
static constexpr int PACKET = 256;              // fotogrammi per pacchetto
static constexpr int STREAMS = 8;

struct Ring {
    int16_t data[RING][2];
    std::atomic<uint64_t> write{0};
    uint64_t read = 0;
    int64_t next = 0;                           // quando puo' partire il prossimo
    std::atomic<bool> wanted{false};
};

struct In { bool on = false; string name, ip; int quality = 1, dest = 1; };
struct Out { bool on = false; string name, ip; int bus = 0; };
struct Sent { uint32_t frame = 0; int64_t last = 0; int error = 0; };

static const char *const QUALITY[] = {"Optimal", "Fast", "Medium", "Slow", "Very Slow"};
static const int LATENCY_MS[] = {40, 60, 80, 120, 200};
static const char *const DEST[] = {"cable", "input", "aux", "vaio3"};
static const char *const *const SOURCE = BN;

static Ring rings[BUSES];
static In in[STREAMS];
static Out out[STREAMS];
static Sent sent[STREAMS];

static std::mutex lock;                         // protegge tutto cio' che segue
static bool enabled = true;
static int port = 6980;
static int module_error;

static std::atomic<bool> running{false};
static std::thread sender;
static int sock = -1;
static pw_context *context;
static pw_impl_module *module;
static spa_hook module_hook;
static spa_source *reload_timer;

static int64_t now_ns()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

static void schedule_reload()
{
    if (reload_timer) set_timer(reload_timer, 200000000);
}

// Dice al filo audio quali bus servono alla rete (con lock preso).
static void update_wanted()
{
    for (int b = 0; b < BUSES; b++) {
        bool w = false;
        for (const Out &o : out) {
            in_addr a;
            if (enabled && o.on && o.bus == b && !o.name.empty())
                w |= inet_pton(AF_INET, o.ip.c_str(), &a) == 1;
        }
        rings[b].wanted = w;
    }
}

static void defaults()
{
    {
        std::lock_guard<std::mutex> g(lock);
        enabled = true;
        port = 6980;
        for (int i = 0; i < STREAMS; i++) {
            string name = "Stream" + std::to_string(i + 1);
            in[i] = In{false, name, "", 1, i < 3 ? i + 1 : 0};
            out[i] = Out{false, name, "", 0};
        }
        in[0] = In{true, "alert", VBAN_IP, 1, 1};
        out[0] = Out{true, "Musica", VBAN_IP, 5};
        out[1] = Out{true, "Microfono", VBAN_IP, 6};
        out[2] = Out{true, "pc", VBAN_IP, 1};
        update_wanted();
    }
    schedule_reload();
}

static string host_addresses()
{
    string s;
    ifaddrs *list = nullptr;
    if (getifaddrs(&list) != 0) return s;
    for (ifaddrs *i = list; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || (i->ifa_flags & IFF_LOOPBACK))
            continue;
        char b[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &((sockaddr_in *)i->ifa_addr)->sin_addr, b, sizeof(b));
        s += (s.empty() ? "" : "  ") + string(b);
    }
    freeifaddrs(list);
    return s;
}

// Righe per il file delle impostazioni.
static string text()
{
    std::ostringstream o;
    auto dash = [](const string &s) { return s.empty() ? string("-") : s; };
    std::lock_guard<std::mutex> g(lock);
    o << "vban " << (enabled ? "on" : "off") << "\nvban porta " << port << "\n";
    for (int i = 0; i < STREAMS; i++) {
        string p = "vban in " + std::to_string(i + 1) + " ";
        o << p << (in[i].on ? "on" : "off") << "\n"
          << p << "nome " << dash(in[i].name) << "\n"
          << p << "ip " << dash(in[i].ip) << "\n"
          << p << "qualita " << QUALITY[in[i].quality] << "\n"
          << p << "dest " << DEST[in[i].dest] << "\n";
        p = "vban out " + std::to_string(i + 1) + " ";
        o << p << (out[i].on ? "on" : "off") << "\n"
          << p << "nome " << dash(out[i].name) << "\n"
          << p << "ip " << dash(out[i].ip) << "\n"
          << p << "bus " << SOURCE[out[i].bus] << "\n";
    }
    return o.str();
}

static void send_loop()
{
    struct __attribute__((packed)) {
        char magic[4];
        uint8_t rate, samples, channels, format;
        char name[16];
        uint32_t frame;
        int16_t data[PACKET][2];
    } p;

    while (running) {
        usleep(1000);
        std::lock_guard<std::mutex> g(lock);
        for (int b = 0; b < BUSES; b++) {
            Ring &r = rings[b];
            uint64_t w = r.write.load();
            if (!r.wanted) { r.read = w; continue; }
            if (w - r.read > 8192) r.read = w - 1024;       // rimasti indietro
            int64_t now = now_ns();
            if (w - r.read < PACKET || r.next > now) continue;
            // 256 fotogrammi durano 5,33 ms: un filo meno, per non accumulare.
            r.next = std::max<int64_t>(r.next + 5173333, now - 10666666);
            for (int i = 0; i < PACKET; i++, r.read++)
                memcpy(p.data[i], r.data[r.read & (RING - 1)], sizeof(p.data[i]));

            for (int k = 0; k < STREAMS; k++) {
                const Out &o = out[k];
                if (!o.on || o.bus != b || o.name.empty()) continue;
                sockaddr_in to{};
                to.sin_family = AF_INET;
                to.sin_port = htons(port);
                if (inet_pton(AF_INET, o.ip.c_str(), &to.sin_addr) != 1) continue;
                memcpy(p.magic, "VBAN", 4);
                p.rate = 3;                     // 48000 Hz
                p.samples = PACKET - 1;
                p.channels = 1;                 // 2 canali
                p.format = 1;                   // 16 bit
                memset(p.name, 0, sizeof(p.name));
                memcpy(p.name, o.name.data(), std::min(o.name.size(), sizeof(p.name)));
                Sent &s = sent[k];
                p.frame = s.frame++;
                ssize_t n = sendto(sock, &p, sizeof(p), MSG_DONTWAIT | MSG_NOSIGNAL,
                                   (sockaddr *)&to, sizeof(to));
                s.error = n > 0 ? 0 : errno;
                if (n > 0) s.last = now;        // l'ultimo invio riuscito
            }
        }
    }
}

static string module_args()
{
    std::ostringstream o;
    std::set<string> names;                     // lo stesso nome vale una volta sola
    for (int i = 0; i < STREAMS; i++) {
        const In &s = in[i];
        if (!s.on || s.name.empty() || !names.insert(s.name).second) continue;
        o << "{ matches = [ { sess.name = \"" << s.name << "\"";
        if (!s.ip.empty()) o << " vban.ip = \"" << s.ip << "\"";
        o << " } ] actions = { create-stream = { node.name = \"darkland.vban-in." << i + 1
          << "\" node.description = \"VBAN " << s.name
          << "\" target.object = \"darkland." << DEST[s.dest]
          << "\" sess.latency.msec = " << LATENCY_MS[s.quality]
          << " state.restore-target = false state.restore-props = false } } } ";
    }
    if (names.empty()) return "";
    return "{ source.ip = \"0.0.0.0\" source.port = " + std::to_string(port) +
           " stream.rules = [ " + o.str() + "] }";
}

static void module_gone(void *)
{
    spa_hook_remove(&module_hook);
    module = nullptr;
}

static void reload(void *, uint64_t)
{
    if (module) pw_impl_module_destroy(module);
    module_error = 0;
    string args = enabled ? module_args() : "";
    if (args.empty()) return;
    module = pw_context_load_module(context, "libpipewire-module-vban-recv", args.c_str(), nullptr);
    if (!module) {
        module_error = errno;
        fprintf(stderr, "VBAN: ricezione non avviata: %s\n", strerror(module_error));
        return;
    }
    static pw_impl_module_events events;
    events.version = PW_VERSION_IMPL_MODULE_EVENTS;
    events.destroy = module_gone;
    pw_impl_module_add_listener(module, &module_hook, &events, nullptr);
}

} // namespace vban

// ---------------------------------------------------------------- filo audio
//
// Qui niente memoria allocata, niente lock, niente attese.

static void raise(std::atomic<float> &peak, float v)
{
    float old = peak.load(std::memory_order_relaxed);
    while (v > old && !peak.compare_exchange_weak(old, v)) {}
}

static int16_t to_s16(float x)
{
    return (int16_t)lrintf(std::min(std::max(x, -1.0f), 1.0f) * 32767.0f);
}

static void on_process(void *, spa_io_position *position)
{
    uint32_t n = position->clock.duration;
    if (n == 0 || n > MAX_FRAMES) return;

    bool any_solo = false;
    for (Strip &s : strips) any_solo |= s.solo;

    for (auto &b : mix_buf)
        for (auto &c : b) memset(c, 0, n * sizeof(float));

    float bus_gain[BUSES];
    for (int b = 0; b < BUSES; b++)
        bus_gain[b] = buses[b].mute ? 0.0f : db_gain(buses[b].gain);

    for (int i = 0; i < STRIPS; i++) {
        Strip &s = strips[i];
        const float *l = (const float *)pw_filter_get_dsp_buffer(s.port.l, n);
        const float *r = (const float *)pw_filter_get_dsp_buffer(s.port.r, n);
        bool active = !s.mute && (!any_solo || s.solo);
        bool mono = s.mono;
        float gain = db_gain(s.gain);

        float pl = 0, pr = 0;                   // picchi prima del cursore
        for (uint32_t k = 0; k < n; k++) {
            if (l) pl = std::max(pl, fabsf(l[k]));
            if (r) pr = std::max(pr, fabsf(r[k]));
        }
        raise(s.peak[0], pl);
        raise(s.peak[1], pr);

        for (int b = 0; b < BUSES; b++) {
            float target = active && s.to[b] ? gain * bus_gain[b] : 0.0f;
            float c = cur[i][b];
            cur[i][b] = target;
            if (c == 0.0f && target == 0.0f) continue;
            float step = (target - c) / (float)n;       // rampa: niente scatti
            float *ml = mix_buf[b][0], *mr = mix_buf[b][1];
            for (uint32_t k = 0; k < n; k++) {
                c += step;
                float x = l ? l[k] : 0.0f, y = r ? r[k] : 0.0f;
                if (mono) x = y = (x + y) * 0.5f;
                ml[k] += x * c;
                mr[k] += y * c;
            }
        }
    }

    for (int b = 0; b < BUSES; b++) {
        Bus &u = buses[b];
        float *l = mix_buf[b][0], *r = mix_buf[b][1];
        if (u.mono)
            for (uint32_t k = 0; k < n; k++) l[k] = r[k] = (l[k] + r[k]) * 0.5f;

        vban::Ring &ring = vban::rings[b];
        if (ring.wanted) {
            uint64_t w = ring.write.load(std::memory_order_relaxed);
            for (uint32_t k = 0; k < n; k++, w++) {
                int16_t *f = ring.data[w & (vban::RING - 1)];
                f[0] = to_s16(l[k]);
                f[1] = to_s16(r[k]);
            }
            ring.write.store(w, std::memory_order_release);
        }

        float pl = 0, pr = 0;
        for (uint32_t k = 0; k < n; k++) {
            pl = std::max(pl, fabsf(l[k]));
            pr = std::max(pr, fabsf(r[k]));
        }
        raise(u.peak[0], pl);
        raise(u.peak[1], pr);

        void *ol = pw_filter_get_dsp_buffer(u.port.l, n);
        void *or_ = pw_filter_get_dsp_buffer(u.port.r, n);
        if (ol) memcpy(ol, l, n * sizeof(float));
        if (or_) memcpy(or_, r, n * sizeof(float));
    }
}

// ---------------------------------------------------------------- dispositivi

struct Device { string name, desc; };

// Trova un nodo per nome; "auto" e' il primo dispositivo vero.
static uint32_t find_node(const string &name, bool input)
{
    const char *alsa = input ? "alsa_input." : "alsa_output.";
    const char *blue = input ? "bluez_input." : "bluez_output.";
    for (auto &[id, n] : nodes)
        if (name == "auto" ? starts(n.name, alsa) || starts(n.name, blue) : n.name == name)
            return id;
    return SPA_ID_INVALID;
}

static uint32_t find_port(uint32_t node, bool out, std::initializer_list<const char *> names)
{
    for (const char *name : names)              // l'ordine e' la preferenza
        for (auto &[id, p] : ports)
            if (p.node == node && p.out == out && p.name == name) return id;
    return SPA_ID_INVALID;
}

static std::vector<Device> devices(bool input)
{
    std::vector<Device> v;
    for (auto &[id, n] : nodes) {
        bool ours = starts(n.name, "darkland.");
        bool ok = input ? (starts(n.cls, "Audio/Source") && !ours) || n.name == "darkland.cable"
                        : n.cls == "Audio/Sink" && !ours;
        if (ok) v.push_back({n.name, n.desc.empty() ? n.name : n.desc});
    }
    std::sort(v.begin(), v.end(), [](const Device &a, const Device &b) { return a.name < b.name; });
    return v;
}

// Il nome da mostrare per il dispositivo scelto.
static string label(const string &dev, bool input)
{
    if (dev == "nessuno") return "-";
    uint32_t id = find_node(dev, input);
    if (id == SPA_ID_INVALID) return dev + "  [SCOLLEGATO]";
    const Node &n = nodes[id];
    return (dev == "auto" ? "auto: " : "") + (n.desc.empty() ? n.name : n.desc);
}

// ---------------------------------------------------------------- collegamenti

static void want_link(std::set<Pair> &want, uint32_t out, uint32_t in)
{
    if (out != SPA_ID_INVALID && in != SPA_ID_INVALID) want.insert({out, in});
}

static void drop_link(std::map<Pair, pw_proxy *>::iterator &i)
{
    pw_proxy_destroy(i->second);
    i = made.erase(i);
}

// Calcola i collegamenti che servono, toglie i nostri di troppo, crea i mancanti.
static void relink(void *, uint64_t)
{
    uint32_t self = find_node("darkland.mixer", false);
    if (self == SPA_ID_INVALID) return;
    std::set<Pair> want;

    for (int i = 0; i < STRIPS; i++) {
        if (strips[i].dev == "nessuno") continue;
        uint32_t n = find_node(strips[i].dev, true);
        if (n == SPA_ID_INVALID) continue;
        string p = string("in_") + SN[i];
        want_link(want, find_port(n, true, {"monitor_FL", "capture_FL", "capture_MONO", "capture_AUX0"}),
                  find_port(self, false, {(p + "_FL").c_str()}));
        want_link(want, find_port(n, true, {"monitor_FR", "capture_FR", "capture_MONO", "capture_AUX1", "capture_AUX0"}),
                  find_port(self, false, {(p + "_FR").c_str()}));
    }
    for (int b = 0; b < BUSES; b++) {
        if (buses[b].dev == "nessuno") continue;
        uint32_t n = find_node(buses[b].dev, false);
        if (n == SPA_ID_INVALID) continue;
        string p = BP[b];
        want_link(want, find_port(self, true, {(p + "_FL").c_str()}),
                  find_port(n, false, {"playback_FL", "input_FL", "playback_MONO", "playback_AUX0"}));
        want_link(want, find_port(self, true, {(p + "_FR").c_str()}),
                  find_port(n, false, {"playback_FR", "input_FR", "playback_MONO", "playback_AUX1"}));
    }

    for (auto i = made.begin(); i != made.end();) {
        if (want.count(i->first)) ++i;
        else drop_link(i);
    }

    for (const Pair &w : want) {
        if (made.count(w)) continue;
        bool there = false;
        for (auto &[id, l] : links) there |= l == w;
        if (there) continue;
        pw_properties *p = pw_properties_new(nullptr, nullptr);
        pw_properties_setf(p, PW_KEY_LINK_OUTPUT_NODE, "%u", ports[w.first].node);
        pw_properties_setf(p, PW_KEY_LINK_OUTPUT_PORT, "%u", w.first);
        pw_properties_setf(p, PW_KEY_LINK_INPUT_NODE, "%u", ports[w.second].node);
        pw_properties_setf(p, PW_KEY_LINK_INPUT_PORT, "%u", w.second);
        auto *link = (pw_proxy *)pw_core_create_object(core, "link-factory", PW_TYPE_INTERFACE_Link,
                                                       PW_VERSION_LINK, &p->dict, 0);
        pw_properties_free(p);
        if (link) made[w] = link;
    }
}

// ---------------------------------------------------------------- programmi

// Su quale ingresso virtuale sta suonando un programma (-1: altrove).
static int app_strip(uint32_t id)
{
    for (auto &[lid, l] : links) {
        auto o = ports.find(l.first), i = ports.find(l.second);
        if (o == ports.end() || i == ports.end() || o->second.node != id) continue;
        auto n = nodes.find(i->second.node);
        if (n == nodes.end()) continue;
        if (n->second.name == "darkland.cable") return 0;
        for (int s = 5; s < STRIPS; s++)
            if (n->second.name == string("darkland.") + SN[s]) return s;
    }
    return -1;
}

// volume < 0: lascialo com'e'; mute -1: lascialo com'e'.
static void set_app(App *a, float volume, int mute)
{
    uint8_t buf[1024];
    spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof(buf));
    spa_pod_frame f;
    spa_pod_builder_push_object(&b, &f, SPA_TYPE_OBJECT_Props, SPA_PARAM_Props);
    if (volume >= 0.0f && a->channels) {
        float v = powf(std::min(volume, 100.0f) / 100.0f, 3.0f);
        for (uint32_t i = 0; i < a->channels; i++) a->vol[i] = v;
        spa_pod_builder_prop(&b, SPA_PROP_channelVolumes, 0);
        spa_pod_builder_array(&b, sizeof(float), SPA_TYPE_Float, a->channels, a->vol);
    }
    if (mute != -1) {
        a->mute = mute & 1;
        spa_pod_builder_prop(&b, SPA_PROP_mute, 0);
        spa_pod_builder_bool(&b, a->mute);
    }
    auto *pod = (spa_pod *)spa_pod_builder_pop(&b, &f);
    pw_node_set_param((pw_node *)a->proxy, SPA_PARAM_Props, 0, pod);
}

static int app_volume(const App *a) { return (int)lroundf(cbrtf(a->vol[0]) * 100.0f); }

static string prop(const spa_dict *d, const char *key)
{
    const char *v = spa_dict_lookup(d, key);
    return v ? v : "";
}

static void on_app_info(void *data, const pw_node_info *info)
{
    App *a = (App *)data;
    if (!(info->change_mask & PW_NODE_CHANGE_MASK_PROPS) || !info->props) return;
    a->name = prop(info->props, PW_KEY_APP_NAME);
    if (a->name.empty()) a->name = prop(info->props, PW_KEY_NODE_NAME);
    a->icon = prop(info->props, PW_KEY_APP_ICON_NAME);
    if (a->icon.empty()) a->icon = prop(info->props, PW_KEY_APP_PROCESS_BINARY);
    if (a->icon.empty()) a->icon = a->name;
}

static void on_app_param(void *data, int, uint32_t id, uint32_t, uint32_t, const spa_pod *param)
{
    App *a = (App *)data;
    if (id != SPA_PARAM_Props || !param || !spa_pod_is_object(param)) return;
    if (auto *p = spa_pod_find_prop(param, nullptr, SPA_PROP_channelVolumes))
        a->channels = spa_pod_copy_array(&p->value, SPA_TYPE_Float, a->vol, SPA_N_ELEMENTS(a->vol));
    if (auto *p = spa_pod_find_prop(param, nullptr, SPA_PROP_mute)) {
        bool m;
        if (spa_pod_get_bool(&p->value, &m) >= 0) a->mute = m;
    }
}

static void watch_app(uint32_t id)
{
    static pw_node_events events;
    events.version = PW_VERSION_NODE_EVENTS;
    events.info = on_app_info;
    events.param = on_app_param;
    App *a = new App;
    a->proxy = (pw_proxy *)pw_registry_bind(registry, id, PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, 0);
    if (!a->proxy) { delete a; return; }
    pw_node_add_listener((pw_node *)a->proxy, &a->hook, &events, a);
    uint32_t ids[] = {SPA_PARAM_Props};
    pw_node_subscribe_params((pw_node *)a->proxy, ids, 1);
    apps[id] = a;
}

// ---------------------------------------------------------------- registro

static uint32_t number(const string &s) { return (uint32_t)strtol(s.c_str(), nullptr, 10); }

static void on_global(void *, uint32_t id, uint32_t, const char *type, uint32_t, const spa_dict *props)
{
    if (!props) return;
    if (!strcmp(type, PW_TYPE_INTERFACE_Node)) {
        nodes[id] = Node{prop(props, PW_KEY_NODE_NAME), prop(props, PW_KEY_MEDIA_CLASS),
                         prop(props, PW_KEY_NODE_DESCRIPTION), prop(props, PW_KEY_OBJECT_SERIAL)};
        if (nodes[id].cls == "Stream/Output/Audio" && !starts(nodes[id].name, "darkland."))
            watch_app(id);
    } else if (!strcmp(type, PW_TYPE_INTERFACE_Metadata)) {
        if (prop(props, PW_KEY_METADATA_NAME) != "default") return;
        metadata = (pw_proxy *)pw_registry_bind(registry, id, PW_TYPE_INTERFACE_Metadata,
                                                PW_VERSION_METADATA, 0);
        metadata_id = id;
    } else if (!strcmp(type, PW_TYPE_INTERFACE_Port)) {
        ports[id] = Port{number(prop(props, PW_KEY_NODE_ID)), prop(props, PW_KEY_PORT_NAME),
                         prop(props, PW_KEY_PORT_DIRECTION) == "out"};
    } else if (!strcmp(type, PW_TYPE_INTERFACE_Link)) {
        links[id] = Pair{number(prop(props, PW_KEY_LINK_OUTPUT_PORT)),
                         number(prop(props, PW_KEY_LINK_INPUT_PORT))};
    } else {
        return;
    }
    arm_timer();
}

static void on_global_remove(void *, uint32_t id)
{
    if (auto l = links.find(id); l != links.end()) {
        if (auto m = made.find(l->second); m != made.end()) drop_link(m);
        links.erase(l);
    }
    if (ports.count(id)) {
        for (auto m = made.begin(); m != made.end();) {
            if (m->first.first == id || m->first.second == id) drop_link(m);
            else ++m;
        }
        ports.erase(id);
    }
    if (metadata && metadata_id == id) {
        pw_proxy_destroy(metadata);
        metadata = nullptr;
    }
    if (auto a = apps.find(id); a != apps.end()) {
        spa_hook_remove(&a->second->hook);
        pw_proxy_destroy(a->second->proxy);
        delete a->second;
        apps.erase(a);
    }
    nodes.erase(id);
    arm_timer();
}

// ---------------------------------------------------------------- impostazioni

static string run_command(const string &line);

static void defaults()
{
    for (Strip &s : strips) {
        s.gain = 0;
        s.mute = s.solo = s.mono = false;
        s.dev = "nessuno";
        for (auto &t : s.to) t = false;
    }
    for (Bus &b : buses) {
        b.gain = 0;
        b.mute = b.mono = false;
        b.dev = "nessuno";
    }
    enum { A1, A2, B1 = 5, B2, B3 };
    strips[0].to[B1] = true;                            // cable -> b1
    strips[1].to[B2] = true;                            // microfono -> b2
    strips[1].gain = 12;
    for (int i = 2; i < 5; i++) strips[i].to[A1] = strips[i].to[B1] = true;
    strips[5].to[A1] = true;                            // input -> a1
    strips[6].to[A1] = strips[6].to[A2] = true;         // aux -> a1 a2
    strips[7].to[A1] = strips[7].to[B1] = true;         // vaio3 -> a1 b1
    buses[A2].gain = -21.1f;
    buses[B2].gain = 12;

    strips[0].dev = "darkland.cable";
    strips[1].dev = "auto";
    strips[5].dev = "darkland.input";
    strips[6].dev = "darkland.aux";
    strips[7].dev = "darkland.vaio3";
    buses[A1].dev = "auto";
    buses[B1].dev = "darkland.b1";
    buses[B2].dev = "darkland.b2";
    buses[B3].dev = "darkland.b3";
    vban::defaults();
}

// Il file delle impostazioni e' fatto degli stessi comandi del client,
// piu' le righe "dev <canale> <nome>".
static string settings_text()
{
    std::ostringstream o;
    for (int i = 0; i < STRIPS; i++) {
        const Strip &s = strips[i];
        o << "gain " << SN[i] << " " << s.gain << "\nmute " << SN[i] << " " << si(s.mute)
          << "\nmono " << SN[i] << " " << si(s.mono) << "\nsolo " << SN[i] << " " << si(s.solo) << "\n";
        for (int b = 0; b < BUSES; b++)
            o << "via " << SN[i] << " " << BN[b] << " " << si(s.to[b]) << "\n";
        o << "dev " << SN[i] << " " << s.dev << "\n";
    }
    for (int b = 0; b < BUSES; b++) {
        const Bus &u = buses[b];
        o << "gain " << BN[b] << " " << u.gain << "\nmute " << BN[b] << " " << si(u.mute)
          << "\nmono " << BN[b] << " " << si(u.mono) << "\ndev " << BN[b] << " " << u.dev << "\n";
    }
    return o.str() + vban::text();
}

static bool write_settings(const char *name, const string &text)
{
    string path = config_file(name), tmp = path + ".tmp";
    {
        std::ofstream f(tmp);
        f << text;
        f.close();
        if (!f) return false;
    }
    return rename(tmp.c_str(), path.c_str()) == 0;
}

static void read_settings(const char *name)
{
    std::ifstream f(config_file(name));
    if (!f) return;
    string line;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        string cmd, ch, dev;
        in >> cmd >> ch >> dev;
        if (cmd != "dev") { run_command(line); continue; }
        if (dev.empty()) continue;
        int s = strip_index(ch), b = bus_index(ch);
        if (s >= 0) strips[s].dev = dev;
        else if (b >= 0) buses[b].dev = dev;
    }
}

static void autosave()
{
    static string last_saved;
    string t = settings_text();
    if (t != last_saved && write_settings("impostazioni.conf", t)) last_saved = t;
}

// ---------------------------------------------------------------- stato

static string vban_json()
{
    using namespace vban;
    std::ostringstream o;
    string hosts = host_addresses();
    std::lock_guard<std::mutex> g(lock);
    int64_t now = now_ns();
    o << "{\"on\":" << yes(enabled) << ",\"port\":" << port << ",\"hosts\":" << quoted(hosts)
      << ",\"rxError\":" << quoted(module_error ? strerror(module_error) : "") << ",\"in\":[";
    for (int i = 0; i < STREAMS; i++) {
        const In &s = in[i];
        bool seen = enabled && s.on &&
                    find_node("darkland.vban-in." + std::to_string(i + 1), false) != SPA_ID_INVALID;
        o << (i ? "," : "") << "{\"on\":" << yes(s.on) << ",\"name\":" << quoted(s.name)
          << ",\"ip\":" << quoted(s.ip) << ",\"quality\":\"" << QUALITY[s.quality]
          << "\",\"dest\":\"" << DEST[s.dest] << "\",\"seen\":" << yes(seen) << "}";
    }
    o << "],\"out\":[";
    for (int i = 0; i < STREAMS; i++) {
        const Out &s = out[i];
        bool live = enabled && s.on;
        bool ok = live && sent[i].last && now - sent[i].last < 1000000000;
        o << (i ? "," : "") << "{\"on\":" << yes(s.on) << ",\"name\":" << quoted(s.name)
          << ",\"ip\":" << quoted(s.ip) << ",\"bus\":\"" << SOURCE[s.bus] << "\",\"ok\":" << yes(ok)
          << ",\"error\":" << quoted(live && sent[i].error ? strerror(sent[i].error) : "") << "}";
    }
    o << "]}";
    return o.str();
}

static string state_json()
{
    std::ostringstream o;
    auto dev = [&](const string &d, bool input) {
        o << "\"dev\":" << quoted(d) << ",\"label\":" << quoted(label(d, input)) << ",\"missing\":"
          << yes(d != "nessuno" && find_node(d, input) == SPA_ID_INVALID);
    };
    o << "{\"saved\":" << yes(access(config_file("salvate.conf").c_str(), R_OK) == 0) << ",\"strips\":[";
    for (int i = 0; i < STRIPS; i++) {
        const Strip &s = strips[i];
        o << (i ? "," : "") << "{\"gain\":" << s.gain << ",\"mute\":" << yes(s.mute)
          << ",\"mono\":" << yes(s.mono) << ",\"to\":[";
        for (int b = 0; b < BUSES; b++) o << (b ? "," : "") << yes(s.to[b]);
        o << "],";
        dev(s.dev, true);
        o << "}";
    }
    o << "],\"buses\":[";
    for (int b = 0; b < BUSES; b++) {
        const Bus &u = buses[b];
        o << (b ? "," : "") << "{\"gain\":" << u.gain << ",\"mute\":" << yes(u.mute)
          << ",\"mono\":" << yes(u.mono) << ",";
        dev(u.dev, false);
        o << "}";
    }
    o << "],\"vban\":" << vban_json() << ",\"apps\":[";
    bool first = true;
    for (auto &[id, a] : apps) {
        int s = app_strip(id);
        if (s == -1) continue;
        o << (first ? "" : ",") << "{\"id\":" << id << ",\"strip\":" << s << ",\"name\":" << quoted(a->name)
          << ",\"icon\":" << quoted(a->icon) << ",\"vol\":" << app_volume(a)
          << ",\"mute\":" << yes(a->mute) << "}";
        first = false;
    }
    o << "]";
    for (bool input : {true, false}) {
        o << (input ? ",\"inputs\":[" : ",\"outputs\":[");
        const char *sep = "";
        for (const Device &d : devices(input)) {
            o << sep << "{\"name\":" << quoted(d.name) << ",\"desc\":" << quoted(d.desc) << "}";
            sep = ",";
        }
        o << "]";
    }
    o << "}";
    return o.str();
}

// ---------------------------------------------------------------- comandi

static void meters(void *, uint64_t);

static const char HELP[] =
    "comandi:\n"
    "  stato | livelli | picchi | reset | salva | carica | riavvia\n"
    "  gain  <canale> <dB da -60 a 12>\n"
    "  mute  <canale> si|no\n"
    "  mono  <canale> si|no\n"
    "  solo  <ingresso> si|no\n"
    "  via   <ingresso> <bus> si|no\n"
    "  app [<numero> volume <0-100> | <numero> mute si|no | <numero> sposta cable|input|aux|vaio3]\n"
    "  vban [on|off | porta <n> | in|out <1-8> on|off|nome|ip|qualita|dest|bus <valore>]\n"
    "  dispositivi\n"
    "  dispositivo <1-5|a1-a5> <numero|nome|auto|nessuno>\n"
    "ingressi: 1(cable) 2(mic) 3 4 5 input aux vaio3   bus: a1-a5 b1-b3\n";

static bool parse_float(const string &s, float &v)
{
    char *end = nullptr;
    v = strtof(s.c_str(), &end);
    return !s.empty() && !*end && std::isfinite(v);
}

static string cmd_status()
{
    std::ostringstream o;
    char b[200];
    o << "INGRESSI\n";
    for (int i = 0; i < STRIPS; i++) {
        const Strip &s = strips[i];
        snprintf(b, sizeof(b), "  %-6s %6.1f dB %s%s%s ->", SN[i], s.gain.load(), s.mute ? "[mute]" : "",
                 s.solo ? "[solo]" : "", s.mono ? "[mono]" : "");
        o << b;
        for (int k = 0; k < BUSES; k++)
            if (s.to[k]) o << " " << BP[k];
        o << "   (" << label(s.dev, true) << ")\n";
    }
    o << "USCITE\n";
    for (int k = 0; k < BUSES; k++) {
        const Bus &u = buses[k];
        snprintf(b, sizeof(b), "  %-6s %6.1f dB %s%s", BP[k], u.gain.load(), u.mute ? "[mute]" : "",
                 u.mono ? "[mono]" : "");
        o << b << "   (" << label(u.dev, false) << ")\n";
    }
    o << "collegamenti del motore: " << made.size() << "\n";
    return o.str();
}

static string cmd_peaks()
{
    std::ostringstream o;
    meters(nullptr, 0);
    for (int i = 0; i < STRIPS + BUSES; i++) {
        o << (i < STRIPS ? SN[i] : BN[i - STRIPS]) << " " << hold[i] << "\n";
        hold[i] = 0;
    }
    return o.str();
}

static string cmd_devices()
{
    std::ostringstream o;
    for (bool input : {false, true}) {
        o << (input ? "INGRESSI (per 1-5)\n" : "USCITE (per a1-a5)\n");
        auto v = devices(input);
        for (size_t i = 0; i < v.size(); i++) o << "  " << i + 1 << ". " << v[i].desc << "\n";
        if (v.empty()) o << "  (nessuno)\n";
    }
    return o.str();
}

// Accetta il numero dell'elenco, il nome esatto o un pezzo della descrizione.
static string choose_device(const string &want, bool input, string &chosen)
{
    auto lower = [](string s) {
        for (char &c : s) c = (char)tolower((unsigned char)c);
        return s;
    };
    auto v = devices(input);
    char *end = nullptr;
    long n = strtol(want.c_str(), &end, 10);
    if (!*end) {
        if (n < 1 || n > (long)v.size()) return "errore: numero non in elenco (vedi: dispositivi)\n";
        chosen = v[n - 1].name;
        return "";
    }
    std::vector<string> found;
    for (const Device &d : v) {
        if (d.name == want) { chosen = d.name; return ""; }
        if (lower(d.desc).find(lower(want)) != string::npos) found.push_back(d.name);
    }
    if (found.size() > 1) return "errore: piu' dispositivi corrispondono, usa il numero\n";
    if (found.empty()) return "errore: dispositivo non trovato (vedi: dispositivi)\n";
    chosen = found[0];
    return "";
}

static string cmd_device(const string &line, int strip, int bus)
{
    std::istringstream in(line);
    string cmd, ch, want, chosen;
    in >> cmd >> ch >> std::ws;
    std::getline(in, want);
    rtrim(want);
    bool input = strip != -1;
    if (want == "auto" || want == "nessuno") chosen = want;
    else if (string err = choose_device(want, input, chosen); chosen.empty()) return err;
    (input ? strips[strip].dev : buses[bus].dev) = chosen;
    arm_timer();
    return "ok: " + label(chosen, input) + "\n";
}

static string cmd_apps()
{
    std::ostringstream o;
    o << "PROGRAMMI\n";
    for (auto &[id, a] : apps) {
        int s = app_strip(id);
        o << "  " << id << "  " << a->name << "  " << app_volume(a) << "%" << (a->mute ? " [mute]" : "")
          << "  -> " << (s == -1 ? "altro" : s == 0 ? "cable" : SN[s]) << "\n";
    }
    return o.str();
}

static string move_app(uint32_t id, const string &to)
{
    if (metadata && (to == "cable" || to == "input" || to == "aux" || to == "vaio3"))
        for (auto &[nid, n] : nodes) {
            if (n.name != "darkland." + to || n.serial.empty()) continue;
            auto *m = (pw_metadata *)metadata;
            pw_metadata_set_property(m, id, "target.node", nullptr, nullptr);
            pw_metadata_set_property(m, id, PW_KEY_TARGET_OBJECT, "Spa:Id", n.serial.c_str());
            return "ok\n";
        }
    return "errore: ingresso non valido (cable, input, aux, vaio3)\n";
}

static int choice(const string &v, const char *const *names, int count)
{
    int found = -1;
    for (int i = 0; i < count; i++)
        if (!strcasecmp(names[i], v.c_str())) found = i;
    return found;
}

static string set_stream(bool input, int i, const string &field, const string &value)
{
    using namespace vban;
    In &r = in[i];
    Out &t = out[i];
    if (field == "on" || field == "off") {
        (input ? r.on : t.on) = field == "on";
    } else if (field == "nome") {
        if (value.size() > 16 || value.find_first_of("\"\\{}[]") != string::npos || value[0] == '~')
            return "errore: nome di massimo 16 caratteri, senza virgolette o parentesi\n";
        (input ? r.name : t.name) = value;
    } else if (field == "ip") {
        in_addr a;
        if (!value.empty() && inet_pton(AF_INET, value.c_str(), &a) != 1)
            return "errore: indirizzo IP non valido\n";
        (input ? r.ip : t.ip) = value;
    } else {
        int *to = nullptr, v = -1;
        if (input && field == "qualita") { to = &r.quality; v = choice(value, QUALITY, 5); }
        if (input && field == "dest") { to = &r.dest; v = choice(value, DEST, 4); }
        if (!input && field == "bus") { to = &t.bus; v = choice(value, SOURCE, BUSES); }
        if (v == -1) return "errore: campo o valore non valido\n";
        *to = v;
    }
    return "";
}

static string cmd_vban(const string &line)
{
    std::istringstream in(line);
    string cmd, sub, num, field, value;
    in >> cmd >> sub;
    if (sub == "on" || sub == "off") {
        {
            std::lock_guard<std::mutex> g(vban::lock);
            vban::enabled = sub == "on";
            vban::update_wanted();
        }
        vban::schedule_reload();
        return "ok\n";
    }
    if (sub == "porta") {
        int p = 0;
        in >> p;
        if (p < 1024 || p > 65535) return "errore: porta da 1024 a 65535\n";
        {
            std::lock_guard<std::mutex> g(vban::lock);
            vban::port = p;
        }
        vban::schedule_reload();
        return "ok\n";
    }
    bool input = sub == "in";
    in >> num >> field >> std::ws;
    std::getline(in, value);
    rtrim(value);
    int i = (int)strtol(num.c_str(), nullptr, 10) - 1;
    if ((!input && sub != "out") || i < 0 || i >= vban::STREAMS)
        return "errore: uso: vban on|off | porta <n> | in|out <1-8> on|off|nome|ip|qualita|dest|bus <valore>\n";
    if (value == "-") value = "";
    string err;
    {
        std::lock_guard<std::mutex> g(vban::lock);
        err = set_stream(input, i, field, value);
        vban::update_wanted();
    }
    if (!err.empty()) return err;
    if (input) vban::schedule_reload();
    return "ok\n";
}

static string run_command(const string &line)
{
    std::istringstream in(line);
    string cmd, b, c, d;
    in >> cmd >> b >> c >> d;
    int strip = strip_index(b), bus = bus_index(b);
    bool channel = strip != -1 || bus != -1, on = false;

    auto yesno = [&on](const string &s) {
        on = s == "si";
        return on || s == "no";
    };

    if (cmd == "stato") return cmd_status();
    if (cmd == "picchi") return cmd_peaks();

    if (cmd == "gain" && channel) {
        float v;
        if (!parse_float(c, v)) return "errore: valore in dB non valido\n";
        v = std::min(std::max(v, GAIN_MIN), GAIN_MAX);
        (strip != -1 ? strips[strip].gain : buses[bus].gain) = v;
        return "ok\n";
    }
    if (cmd == "mute" && channel && yesno(c)) {
        (strip != -1 ? strips[strip].mute : buses[bus].mute) = on;
        return "ok\n";
    }
    if (cmd == "mono" && channel && yesno(c)) {
        (strip != -1 ? strips[strip].mono : buses[bus].mono) = on;
        return "ok\n";
    }
    if (cmd == "solo" && strip != -1 && yesno(c)) {
        strips[strip].solo = on;
        return "ok\n";
    }
    if (cmd == "via" && strip != -1 && bus_index(c) != -1 && yesno(d)) {
        strips[strip].to[bus_index(c)] = on;
        return "ok\n";
    }

    if (cmd == "app" && b.empty()) return cmd_apps();
    if (cmd == "app" && (c == "sposta" || c == "volume" || (c == "mute" && yesno(d)))) {
        uint32_t id = (uint32_t)strtoul(b.c_str(), nullptr, 10);
        auto a = apps.find(id);
        if (a == apps.end()) return "errore: programma non trovato (vedi: app)\n";
        if (c == "sposta") return move_app(id, d);
        if (c == "mute") {
            set_app(a->second, -1.0f, on);
            return "ok\n";
        }
        float v;
        if (!parse_float(d, v)) return "errore: volume da 0 a 100\n";
        set_app(a->second, std::max(v, 0.0f), -1);
        return "ok\n";
    }

    if (cmd == "dispositivi") return cmd_devices();
    if (cmd == "dispositivo" && !c.empty() && ((strip >= 0 && strip < 5) || (bus >= 0 && bus < 5)))
        return cmd_device(line, strip, bus);

    if (cmd == "vban") return b.empty() ? vban_json() + "\n" : cmd_vban(line);

    if (cmd == "salva")
        return write_settings("salvate.conf", settings_text()) ? "ok\n"
                                                               : "errore: non riesco a scrivere il file\n";
    if (cmd == "carica") {
        if (access(config_file("salvate.conf").c_str(), R_OK) != 0)
            return "errore: non c'e' ancora nulla di salvato\n";
        defaults();
        read_settings("salvate.conf");
        arm_timer();
        return "ok\n";
    }
    if (cmd == "riavvia") {                     // lo riaccende systemd
        pw_main_loop_quit(mainloop);
        return "ok\n";
    }
    if (cmd == "reset") {
        defaults();
        arm_timer();
        return "ok\n";
    }
    return HELP;
}

// ---------------------------------------------------------------- socket
//
// Tre tipi di client: un comando e via; "livelli", che riceve solo i livelli;
// "ui", la finestra, che riceve stato ("S ") e livelli ("L ") e manda comandi.

struct Ui {
    int fd = -1;
    spa_source *source = nullptr;
    string input, last;
};

static std::vector<int> watchers;
static std::vector<Ui *> uis;

// Falso se il client va chiuso. Un client lento perde la riga, non si blocca nulla.
static bool send_line(int fd, const string &s)
{
    ssize_t n = send(fd, s.data(), s.size(), MSG_DONTWAIT | MSG_NOSIGNAL);
    return n == (ssize_t)s.size() || (n < 0 && errno == EAGAIN);
}

static bool ui_state(Ui *u, bool force)
{
    string s = state_json();
    if (!force && s == u->last) return true;
    u->last = s;
    return send_line(u->fd, "S " + s + "\n");
}

static void ui_close(size_t i)
{
    Ui *u = uis[i];
    pw_loop_destroy_source(loop, u->source);    // chiude anche il socket
    delete u;
    uis.erase(uis.begin() + i);
}

static void ui_commands(Ui *u)
{
    bool any = false;
    for (size_t p; (p = u->input.find('\n')) != string::npos;) {
        string line = u->input.substr(0, p);
        u->input.erase(0, p + 1);
        if (!line.empty() && line != "ui") run_command(line);
        any = true;
    }
    if (any) ui_state(u, true);
}

static void on_ui(void *data, int fd, uint32_t mask)
{
    Ui *u = (Ui *)data;
    bool open = false;
    if (mask & SPA_IO_IN) {
        char b[1024];
        ssize_t n = recv(fd, b, sizeof(b), MSG_DONTWAIT);
        open = n > 0 || (n < 0 && errno == EAGAIN);
        if (n > 0) {
            u->input.append(b, n);
            ui_commands(u);
        }
    }
    if (open && !(mask & (SPA_IO_ERR | SPA_IO_HUP)) && u->input.size() <= 8192) return;
    for (size_t i = 0; i < uis.size(); i++)
        if (uis[i] == u) { ui_close(i); break; }
}

static void on_client(void *, int listener, uint32_t)
{
    int fd = accept(listener, nullptr, nullptr);
    if (fd < 0) return;
    timeval wait{0, 200000};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
    char b[512];
    ssize_t n = read(fd, b, sizeof(b) - 1);
    if (n > 0) {
        b[n] = 0;
        if (!strcmp(b, "livelli") && watchers.size() < 16) {
            watchers.push_back(fd);
            return;
        }
        if (!strncmp(b, "ui\n", 3) && uis.size() < 8) {
            Ui *u = new Ui;
            u->fd = fd;
            u->input.assign(b + 3, n - 3);
            u->source = pw_loop_add_io(loop, fd, SPA_IO_IN | SPA_IO_ERR | SPA_IO_HUP, true, on_ui, u);
            uis.push_back(u);
            ui_state(u, true);
            ui_commands(u);
            return;
        }
        string r = run_command(b);
        send(fd, r.data(), r.size(), MSG_NOSIGNAL);
    }
    close(fd);
}

// Ogni 50 ms: livelli a chi li guarda. Ogni secondo: salvataggio automatico.
static void meters(void *, uint64_t)
{
    static int tick;
    string line;
    char b[32];
    for (int i = 0; i < STRIPS + BUSES; i++)
        for (int c = 0; c < 2; c++) {
            float v = (i < STRIPS ? strips[i].peak[c] : buses[i - STRIPS].peak[c]).exchange(0);
            hold[i] = fmaxf(hold[i], v);
            snprintf(b, sizeof(b), "%.5f ", v);
            line += b;
        }
    line += "\n";

    for (size_t i = 0; i < watchers.size();) {
        if (send_line(watchers[i], line)) { i++; continue; }
        close(watchers[i]);
        watchers.erase(watchers.begin() + i);
    }
    tick++;
    if (tick % 20 == 0) autosave();
    for (size_t i = 0; i < uis.size();) {
        if (send_line(uis[i]->fd, "L " + line) && (tick % 10 || ui_state(uis[i], false))) i++;
        else ui_close(i);
    }
}

// ---------------------------------------------------------------- client

static int show_levels(int fd)
{
    static const char *const NAMES[] = {"Cable", "Microfono", "Ingresso 3", "Ingresso 4", "Ingresso 5",
                                        "Input", "AUX", "VAIO3", "A1", "A2", "A3", "A4", "A5", "B1", "B2", "B3"};
    constexpr int WIDTH = 24, RED = 20;
    FILE *f = fdopen(fd, "r");
    if (!f) return 1;
    float shown[STRIPS + BUSES][2];
    for (auto &s : shown) s[0] = s[1] = GAIN_MIN;
    char line[1024];
    printf("\033[2J");
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        printf("\033[H DarkLand Mixer - livelli (Ctrl+C per uscire)\033[K\n");
        for (int i = 0; i < STRIPS + BUSES; i++) {
            if (i == 0) printf("\n INGRESSI    %-*s  %-*s\033[K\n", WIDTH, "sinistra", WIDTH, "destra");
            if (i == STRIPS) printf("\n USCITE\033[K\n");
            printf(" %-10s ", NAMES[i]);
            for (int c = 0; c < 2; c++) {
                float v = strtof(p, &p);
                float &s = shown[i][c];
                s = fmaxf(v > 0 ? 20.0f * log10f(v) : GAIN_MIN, s - 1.5f);      // scende piano
                float x = std::min(std::max(s, GAIN_MIN), GAIN_MAX);
                int n = (int)lroundf((x + 60.0f) / 72.0f * WIDTH);
                printf(" \033[38;2;168;85;247m");
                for (int k = 0; k < WIDTH; k++) {
                    if (k == RED) printf("\033[38;2;255;90;90m");
                    printf("%s", k < n ? "█" : "·");
                }
                printf("\033[0m");
            }
            printf("\033[K\n");
        }
        fflush(stdout);
    }
    return 0;
}

static int client(int argc, char **argv)
{
    string msg;
    for (int i = 1; i < argc; i++) msg += (i > 1 ? " " : "") + string(argv[i]);
    if (msg.empty()) msg = "aiuto";
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un a = address();
    if (fd < 0 || connect(fd, (sockaddr *)&a, sizeof(a)) < 0) {
        fputs("il motore non risponde (systemctl --user status darkland-mixer)\n", stderr);
        return 1;
    }
    if (write(fd, msg.data(), msg.size()) < 0) return 1;
    if (msg == "livelli") return show_levels(fd);
    char b[4096];
    for (ssize_t n; (n = read(fd, b, sizeof(b))) > 0;) fwrite(b, 1, n, stdout);
    close(fd);
    return 0;
}

// ---------------------------------------------------------------- avvio

static void on_quit(void *, int) { pw_main_loop_quit(mainloop); }

static void on_core_error(void *, uint32_t id, int, int res, const char *message)
{
    if (id != PW_ID_CORE || res != -EPIPE) return;
    fprintf(stderr, "PipeWire chiuso: %s\n", message);
    exit_code = 1;                              // systemd ci riaccende
    pw_main_loop_quit(mainloop);
}

static void *add_port(spa_direction dir, const string &name)
{
    return pw_filter_add_port(filter, dir, PW_FILTER_PORT_FLAG_MAP_BUFFERS, sizeof(void *),
                              pw_properties_new(PW_KEY_FORMAT_DSP, "32 bit float mono audio",
                                                PW_KEY_PORT_NAME, name.c_str(), nullptr),
                              nullptr, 0);
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "--motore")) return client(argc, argv);

    pw_init(&argc, &argv);
    defaults();
    read_settings("impostazioni.conf");

    mainloop = pw_main_loop_new(nullptr);
    loop = pw_main_loop_get_loop(mainloop);
    pw_loop_add_signal(loop, SIGINT, on_quit, nullptr);
    pw_loop_add_signal(loop, SIGTERM, on_quit, nullptr);
    pw_context *context = pw_context_new(loop, nullptr, 0);
    core = pw_context_connect(context, nullptr, 0);
    if (!core) {
        fputs("PipeWire non disponibile\n", stderr);
        return 1;
    }
    static spa_hook core_hook, filter_hook, reg_hook;
    static pw_core_events core_events;
    core_events.version = PW_VERSION_CORE_EVENTS;
    core_events.error = on_core_error;
    pw_core_add_listener(core, &core_hook, &core_events, nullptr);

    static pw_filter_events filter_events;
    filter_events.version = PW_VERSION_FILTER_EVENTS;
    filter_events.process = on_process;
    filter = pw_filter_new(core, "darkland.mixer",
                           pw_properties_new(PW_KEY_NODE_NAME, "darkland.mixer",
                                             PW_KEY_NODE_DESCRIPTION, "DarkLand Mixer",
                                             PW_KEY_MEDIA_TYPE, "Audio",
                                             PW_KEY_MEDIA_CATEGORY, "Filter",
                                             PW_KEY_NODE_AUTOCONNECT, "false",
                                             PW_KEY_NODE_LATENCY, "512/48000",
                                             PW_KEY_NODE_ALWAYS_PROCESS, "true",
                                             PW_KEY_NODE_WANT_DRIVER, "true", nullptr));
    pw_filter_add_listener(filter, &filter_hook, &filter_events, nullptr);
    for (int i = 0; i < STRIPS; i++) {
        string p = string("in_") + SN[i];
        strips[i].port.l = add_port(PW_DIRECTION_INPUT, p + "_FL");
        strips[i].port.r = add_port(PW_DIRECTION_INPUT, p + "_FR");
    }
    for (int b = 0; b < BUSES; b++) {
        string p = BP[b];
        buses[b].port.l = add_port(PW_DIRECTION_OUTPUT, p + "_FL");
        buses[b].port.r = add_port(PW_DIRECTION_OUTPUT, p + "_FR");
    }
    if (pw_filter_connect(filter, PW_FILTER_FLAG_RT_PROCESS, nullptr, 0) < 0) {
        fputs("impossibile avviare il filtro\n", stderr);
        return 1;
    }

    vban::context = context;
    vban::sock = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    vban::reload_timer = pw_loop_add_timer(loop, vban::reload, nullptr);
    vban::schedule_reload();
    vban::running = true;
    vban::sender = std::thread(vban::send_loop);

    timer = pw_loop_add_timer(loop, relink, nullptr);
    timespec every{0, 50000000};
    pw_loop_update_timer(loop, pw_loop_add_timer(loop, meters, nullptr), &every, &every, false);

    static pw_registry_events reg_events;
    reg_events.version = PW_VERSION_REGISTRY_EVENTS;
    reg_events.global = on_global;
    reg_events.global_remove = on_global_remove;
    registry = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
    pw_registry_add_listener(registry, &reg_hook, &reg_events, nullptr);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un a = address();
    unlink(a.sun_path);
    if (bind(fd, (sockaddr *)&a, sizeof(a)) < 0 || listen(fd, 8) < 0) {
        perror("socket");
        _exit(1);
    }
    pw_loop_add_io(loop, fd, SPA_IO_IN, true, on_client, nullptr);

    pw_main_loop_run(mainloop);

    autosave();
    unlink(a.sun_path);
    vban::running = false;
    if (vban::sender.joinable()) vban::sender.join();
    if (vban::module) pw_impl_module_destroy(vban::module);
    if (vban::sock >= 0) close(vban::sock);
    pw_filter_destroy(filter);
    pw_proxy_destroy((pw_proxy *)registry);
    pw_core_disconnect(core);
    pw_context_destroy(context);
    pw_main_loop_destroy(mainloop);
    pw_deinit();
    return exit_code;
}
