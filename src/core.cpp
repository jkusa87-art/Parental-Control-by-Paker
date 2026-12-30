#include "core.h"
#include <algorithm>
#include <cstdio>
#include <set>

std::string lower(std::string s) { for (char &c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }

std::vector<std::string> split(const std::string &s, char c) {
    std::vector<std::string> v; size_t a = 0;
    for (;;) {
        size_t b = s.find(c, a);
        if (b == std::string::npos) { v.push_back(s.substr(a)); return v; }
        v.push_back(s.substr(a, b - a)); a = b + 1;
    }
}
bool number(const std::string &s, int64_t &v) {
    size_t i = !s.empty() && s[0] == '-';
    if (s.size() <= i || s.size() > 15) return false;
    int64_t n = 0;
    for (size_t k = i; k < s.size(); k++) { if (s[k] < '0' || s[k] > '9') return false; n = n * 10 + (s[k] - '0'); }
    v = i ? -n : n; return true;
}
static std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

Local localFrom(int64_t t) {
    int64_t d = t >= 0 ? t / 86400 : (t - 86399) / 86400, z = d + 719468;   // data z liczby dni
    int64_t era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097;
    int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int64_t mp = (5 * doy + 2) / 153, day = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9, y = yoe + era * 400 + (m <= 2);
    char b[48]; snprintf(b, sizeof b, "%04d-%02d-%02d", (int)y, (int)m, (int)day);
    return {t, b, (int)(((d + 3) % 7 + 7) % 7), (int)(t - d * 86400)};
}

std::string cleanSite(const std::string &in) {
    std::string s = lower(trim(in));
    size_t p = s.find("://"); if (p != std::string::npos) s.erase(0, p + 3);
    s = s.substr(0, s.find_first_of("/?#:"));
    if (s.compare(0, 2, "*.") == 0) s.erase(0, 2);
    if (s.compare(0, 4, "www.") == 0) s.erase(0, 4);
    if (s.size() < 4 || s.size() > 253) return "";
    auto parts = split(s, '.');
    if (parts.size() < 2) return "";
    for (auto &x : parts) {
        if (x.empty() || x.size() > 63 || x[0] == '-' || x.back() == '-') return "";
        for (char c : x) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return "";
    }
    int64_t n; if (number(parts.back(), n)) return "";        // adres IP
    return s;
}
std::string cleanExe(const std::string &in) {
    std::string s = lower(trim(in));
    size_t p = s.find_last_of("\\/"); if (p != std::string::npos) s.erase(0, p + 1);
    if (s.empty() || s.size() > 200 || s.find_first_of("\"<>|*?:;=\n\r\t") != std::string::npos) return "";
    if (s.size() < 5 || s.compare(s.size() - 4, 4, ".exe") != 0) s += ".exe";
    // bez nich Windows nie działa albo dziecko nie może się zalogować
    static const std::set<std::string> keep = {"explorer.exe", "winlogon.exe", "csrss.exe", "lsass.exe", "services.exe", "smss.exe", "svchost.exe",
        "wininit.exe", "dwm.exe", "logonui.exe", "sihost.exe", "ctfmon.exe", "fontdrvhost.exe", "taskhostw.exe", "runtimebroker.exe", "userinit.exe",
        "startmenuexperiencehost.exe", "shellexperiencehost.exe", "searchhost.exe", "textinputhost.exe", "applicationframehost.exe",
        "lockapp.exe", "conhost.exe", "dllhost.exe", "consent.exe", "parentalcontrol.exe"};
    return keep.count(s) ? "" : s;
}

void normalize(Rules &r) {
    for (Day &d : r.days) {
        d.from = std::max(0, std::min(1440, d.from)); d.to = std::max(0, std::min(1440, d.to)); d.limit = std::max(0, std::min(1440, d.limit));
        if (d.to < d.from) d.to = d.from;
    }
    std::vector<App> a; std::set<std::string> seen;
    for (auto &x : r.apps) {
        std::string e = cleanExe(x.exe);
        if (!e.empty() && seen.insert(e).second && a.size() < 300) a.push_back({e, std::max(0, std::min(1440, x.limit))});
    }
    r.apps = a;
    std::vector<std::string> s; seen.clear();
    for (auto &x : r.sites) { std::string e = cleanSite(x); if (!e.empty() && seen.insert(e).second && s.size() < 500) s.push_back(e); }
    r.sites = s;
}

std::string rulesText(const Rules &r) {
    std::string t = "on=" + std::to_string(r.on) + "\nadult=" + std::to_string(r.adult) + "\nai=" + std::to_string(r.ai) + "\n";
    for (int i = 0; i < 7; i++) t += "day" + std::to_string(i) + "=" + std::to_string(r.days[i].from) + "," + std::to_string(r.days[i].to) + "," + std::to_string(r.days[i].limit) + "\n";
    for (auto &a : r.apps) t += "app=" + std::to_string(a.limit) + "," + a.exe + "\n";
    for (auto &s : r.sites) t += "site=" + s + "\n";
    return t;
}
bool parseRules(const std::string &text, Rules &out) {
    Rules r; bool any = false;
    for (auto &line : split(text, '\n')) {
        size_t e = line.find('='); if (e == std::string::npos) continue;
        std::string k = trim(line.substr(0, e)), v = trim(line.substr(e + 1));
        if (k == "on") { r.on = v == "1"; any = true; }
        else if (k == "adult") r.adult = v == "1";
        else if (k == "ai") r.ai = v == "1";
        else if (k.size() == 4 && k.compare(0, 3, "day") == 0 && k[3] >= '0' && k[3] <= '6') {
            auto p = split(v, ','); int64_t a, b, c;
            if (p.size() != 3 || !number(p[0], a) || !number(p[1], b) || !number(p[2], c)) return false;
            auto lim = [](int64_t x) { return (int)std::max<int64_t>(0, std::min<int64_t>(1440, x)); };
            r.days[k[3] - '0'] = {lim(a), lim(b), lim(c)};
        } else if (k == "app") {
            size_t c = v.find(','); int64_t n;
            if (c == std::string::npos || !number(v.substr(0, c), n)) return false;
            r.apps.push_back({v.substr(c + 1), (int)std::max<int64_t>(0, std::min<int64_t>(1440, n))});
        } else if (k == "site") r.sites.push_back(v);
    }
    if (!any) return false;
    normalize(r); out = r; return true;
}

std::string stateText(const State &s) {
    std::string t = "day=" + s.day + "\nused=" + std::to_string(s.used) + "\nbonus=" + std::to_string(s.bonus) + "\nextra=" + std::to_string(s.extraUntil) +
                    "\nlocked=" + std::to_string(s.locked) + "\n";
    for (auto &x : s.running) t += "run=" + std::to_string(x.second) + "," + x.first + "\n";
    for (auto &h : s.history) {
        t += "hist=" + h.first + "," + std::to_string(h.second.used) + "\n";
        for (auto &a : h.second.apps) t += "top=" + h.first + "," + std::to_string(a.second) + "," + a.first + "\n";
    }
    return t;
}
bool parseState(const std::string &text, State &out) {
    State s; int64_t n;
    for (auto &line : split(text, '\n')) {
        size_t e = line.find('='); if (e == std::string::npos) continue;
        std::string k = line.substr(0, e), v = trim(line.substr(e + 1));
        if (k == "day") { s.day = v; continue; }
        if (k == "used" || k == "bonus" || k == "extra" || k == "locked") {
            if (!number(v, n)) return false;
            if (k == "used") s.used = (int)n; else if (k == "bonus") s.bonus = (int)n; else if (k == "extra") s.extraUntil = n; else s.locked = n == 1;
            continue;
        }
        size_t c = v.find(','); if (c == std::string::npos) continue;
        std::string a = v.substr(0, c), b = v.substr(c + 1);
        if (k == "run" && number(a, n)) s.running[b] = (int)n;
        if (k == "hist" && number(b, n)) s.history[a].used = (int)n;
        if (k == "top") { size_t d = b.find(','); if (d != std::string::npos && number(b.substr(0, d), n)) s.history[a].apps[b.substr(d + 1)] = (int)n; }
    }
    if (s.day.size() != 10) return false;
    out = s; return true;
}

void newDay(State &s, const Local &now) {
    if (s.day == now.day) return;
    // powrót do dnia, który już był (przestawiony zegar), oddaje jego zużyty czas, a nie nowy limit
    auto h = s.history.find(now.day);
    s.day = now.day; s.used = h == s.history.end() ? 0 : h->second.used; s.bonus = 0; s.running.clear();
    while (s.history.size() > 30) s.history.erase(s.history.begin());
}

Verdict judge(const Rules &r, const State &s, const Local &now) {
    Verdict v;
    if (!r.on) return v;
    if (s.locked) return {false, 0, R_LOCKED};
    const Day &d = r.days[now.weekday];
    int byLimit = d.limit >= 1440 ? -1 : std::max(0, d.limit * 60 + s.bonus - s.used), byHours = -1;
    if (d.from > 0 || d.to < 1440) {
        bool in = now.second >= d.from * 60 && now.second < d.to * 60;
        int64_t end = in ? now.secs - now.second + d.to * 60 : now.secs;
        end = std::max(end, s.extraUntil);
        byHours = d.to >= 1440 && in ? -1 : (int)std::max<int64_t>(0, end - now.secs);
    }
    if (byHours == 0) return {false, 0, R_HOURS};
    if (byLimit == 0) return {false, 0, R_LIMIT};
    v.left = byLimit < 0 ? byHours : byHours < 0 ? byLimit : std::min(byLimit, byHours);
    v.why = R_OK;
    return v;
}

void addMinutes(const Rules &r, State &s, const Local &now, int m) {
    const Day &d = r.days[now.weekday];
    if (m < 0) {
        if (d.limit < 1440) { s.bonus = std::max(s.bonus + m * 60, -d.limit * 60); }
        if (s.extraUntil > now.secs) s.extraUntil = std::max(now.secs, s.extraUntil + m * 60);
        return;
    }
    if (d.limit < 1440) s.bonus = std::max(s.bonus, s.used - d.limit * 60) + m * 60;
    // gdy godziny kończą się wcześniej niż dodany czas, przedłuż je o tyle samo
    if (d.from > 0 || d.to < 1440) {
        bool in = now.second >= d.from * 60 && now.second < d.to * 60;
        int64_t end = std::max(in ? now.secs - now.second + d.to * 60 : now.secs, s.extraUntil);
        int need = d.limit < 1440 ? d.limit * 60 + s.bonus - s.used : m * 60 + (int)(end - now.secs);
        if (end - now.secs < need && !(in && d.to >= 1440)) s.extraUntil = std::min<int64_t>(end + m * 60, now.secs + need);
    }
}

const App *appRule(const Rules &r, const std::string &exe, const std::string &original) {
    std::string e = lower(exe), o = lower(original);
    for (auto &a : r.apps) if (a.exe == e || (!o.empty() && a.exe == o)) return &a;
    if (r.ai) for (auto &x : aiApps()) if (x == e || x == o) { static const App blocked = {"ai", 0}; return &blocked; }
    return nullptr;
}
bool appBlocked(const Rules &r, const State &s, const std::string &exe, const std::string &original) {
    if (!r.on) return false;
    const App *a = appRule(r, exe, original);
    if (!a) return false;
    auto i = s.running.find(a->exe);
    return a->limit == 0 || (a->limit < 1440 && i != s.running.end() && i->second >= a->limit * 60);
}

const std::vector<std::string> &aiSites() {
    static const std::vector<std::string> v = {"chatgpt.com", "chat.openai.com", "claude.ai", "gemini.google.com", "copilot.microsoft.com", "copilot.com",
        "perplexity.ai", "chat.deepseek.com", "grok.com", "meta.ai", "character.ai", "poe.com", "chat.mistral.ai", "you.com", "janitorai.com", "replika.com"};
    return v;
}
const std::vector<std::string> &aiApps() {
    static const std::vector<std::string> v = {"chatgpt.exe", "claude.exe", "copilot.exe", "perplexity.exe"};
    return v;
}
