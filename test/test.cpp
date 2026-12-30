#include "../src/core.h"
#include <cstdio>
static int bad = 0, n = 0;
#define T(x) do { n++; if (!(x)) { bad++; printf("BŁĄD %d: %s\n", __LINE__, #x); } } while (0)
int main() {
    const int64_t D = 1798588800; // 2026-12-30 00:00, środa
    Local a = localFrom(D + 3600 * 16);
    T(a.day == "2026-12-30"); T(a.weekday == 2); T(a.second == 57600);
    T(localFrom(0).day == "1970-01-01" && localFrom(0).weekday == 3); T(localFrom(1709164800).day == "2024-02-29");
    Rules r; State s; newDay(s, a);
    T(judge(r, s, a).allowed && judge(r, s, a).left == -1);
    r.on = true; T(judge(r, s, a).left == -1);
    r.days[2] = {15 * 60, 20 * 60, 120};
    T(judge(r, s, a).left == 7200);
    s.used = 7200; T(judge(r, s, a).why == R_LIMIT && !judge(r, s, a).allowed);
    s.used = 7230; addMinutes(r, s, a, 15); T(judge(r, s, a).left == 900);
    addMinutes(r, s, a, -15); T(!judge(r, s, a).allowed);
    // przed i po godzinach
    s = State(); newDay(s, a);
    T(judge(r, s, localFrom(D + 3600 * 10)).why == R_HOURS);
    Local late = localFrom(D + 3600 * 19 + 1800); T(judge(r, s, late).left == 1800);
    Local night = localFrom(D + 3600 * 20); T(judge(r, s, night).why == R_HOURS);
    s.used = 600; addMinutes(r, s, night, 30); T(judge(r, s, night).allowed && judge(r, s, night).left == 1800);
    T(!judge(r, s, localFrom(D + 3600 * 20 + 1800)).allowed);
    s = State(); newDay(s, a); s.used = 7200 - 600; addMinutes(r, s, late, 30); T(judge(r, s, late).left == 2400);
    s.locked = true; T(judge(r, s, a).why == R_LOCKED);
    // bez limitu, tylko godziny
    Rules h; h.on = true; h.days[2] = {0, 20 * 60, 1440}; State q; newDay(q, late);
    addMinutes(h, q, late, 30); T(judge(h, q, late).left == 3600);
    h.days[2] = {8 * 60, 1440, 1440}; T(judge(h, State(), late).left == -1);
    h.days[2] = {0, 0, 0}; T(!judge(h, State(), a).allowed);
    // doba: do przodu nowy limit, wstecz nie
    s = State(); newDay(s, a); s.used = s.history[s.day].used = 100;
    newDay(s, localFrom(D + 86400)); T(s.used == 0 && s.day == "2026-12-31"); newDay(s, a); T(s.used == 100);
    // programy
    r.apps = {{"C:\\Gry\\Fortnite.EXE", 0}, {"roblox", 30}, {"explorer.exe", 0}, {"roblox.exe", 5}}; normalize(r);
    T(r.apps.size() == 2 && r.apps[0].exe == "fortnite.exe" && r.apps[1].limit == 30);
    T(appBlocked(r, s, "FORTNITE.exe", "")); T(appBlocked(r, s, "inna.exe", "Fortnite.exe")); T(!appBlocked(r, s, "word.exe", ""));
    T(!appBlocked(r, s, "roblox.exe", "")); s.running["roblox.exe"] = 1800; T(appBlocked(r, s, "roblox.exe", ""));
    T(!appBlocked(r, s, "chatgpt.exe", "")); r.ai = true; T(appBlocked(r, s, "ChatGPT.exe", ""));
    r.on = false; T(!appBlocked(r, s, "fortnite.exe", "")); r.on = true;
    // strony
    T(cleanSite("https://www.TikTok.com/@x?y") == "tiktok.com"); T(cleanSite("*.a-b.pl") == "a-b.pl");
    T(cleanSite("pl") == ""); T(cleanSite("1.2.3.4") == ""); T(cleanSite("a b.pl") == ""); T(cleanSite("x..pl") == "");
    for (auto &x : aiSites()) T(cleanSite(x) == x);
    // zapis i odczyt
    r.sites = {"tiktok.com"}; r.adult = true; Rules r2; T(parseRules(rulesText(r), r2)); T(rulesText(r) == rulesText(r2));
    s.history["2026-12-30"].used = 5; s.history["2026-12-30"].apps["gra, dwa.exe"] = 3; State s2; T(parseState(stateText(s), s2)); T(stateText(s) == stateText(s2));
    T(!parseRules("śmieci", r2)); T(!parseRules("on=1\nday0=a,b,c", r2)); T(!parseState("", s2));
    PinGuard g; for (int i = 0; i < 4; i++) g.fail(100); T(!g.wait(100)); g.fail(100); T(g.wait(100) == 60); g.fail(200); T(g.wait(200) == 120); g.ok(); T(!g.wait(200));
    printf("%d prób, błędów: %d\n", n, bad); return bad != 0;
}
