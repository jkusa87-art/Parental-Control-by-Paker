#pragma once
// Zasady i liczenie czasu – bez Windows, żeby dało się to testować osobno. Napisy w UTF-8.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Day { int from = 0, to = 1440, limit = 1440; };        // minuty; limit 1440 = bez limitu
struct App { std::string exe; int limit = 0; };               // limit 0 = zablokowana, inaczej minuty dziennie
struct Rules {
    bool on = false, adult = false, ai = false;
    Day days[7];                                              // 0 = poniedziałek
    std::vector<App> apps;
    std::vector<std::string> sites;
};
struct Report { int used = 0; std::map<std::string, int> apps; };  // sekundy, apps = program na wierzchu
struct State {
    std::string day;                                          // RRRR-MM-DD
    int used = 0, bonus = 0;                                  // sekundy
    int64_t extraUntil = 0;                                   // czas lokalny w sekundach: zgoda na granie po godzinach
    bool locked = false;                                      // „Zablokuj teraz”
    std::map<std::string, int> running;                       // jak długo dziś działał program z limitem
    std::map<std::string, Report> history;
};
enum Reason { R_OK, R_LIMIT, R_HOURS, R_LOCKED };
struct Verdict { bool allowed = true; int left = -1; Reason why = R_OK; };   // left -1 = bez ograniczeń

struct Local { int64_t secs; std::string day; int weekday, second; };  // secs = sekundy lokalne od 1970
Local localFrom(int64_t localSecs);

void normalize(Rules &r);
std::string rulesText(const Rules &r);
bool parseRules(const std::string &text, Rules &r);
std::string stateText(const State &s);
bool parseState(const std::string &text, State &s);

void newDay(State &s, const Local &now);
Verdict judge(const Rules &r, const State &s, const Local &now);
void addMinutes(const Rules &r, State &s, const Local &now, int minutes);
bool appBlocked(const Rules &r, const State &s, const std::string &exe, const std::string &original);
const App *appRule(const Rules &r, const std::string &exe, const std::string &original);

std::string lower(std::string s);
std::string cleanSite(const std::string &s);                  // "https://www.x.pl/a" → "x.pl", "" = zły adres
std::string cleanExe(const std::string &s);                   // sama nazwa pliku; "" = zła albo chroniona
const std::vector<std::string> &aiSites();
const std::vector<std::string> &aiApps();
std::vector<std::string> split(const std::string &s, char c);
bool number(const std::string &s, int64_t &v);

struct PinGuard {                                             // hamuje zgadywanie PIN-u
    int fails = 0; int64_t until = 0;
    int wait(int64_t now) const { return until > now ? (int)(until - now) : 0; }
    void fail(int64_t now) { if (++fails >= 5) { int64_t w = 60LL << (fails - 5 > 4 ? 4 : fails - 5); until = now + w; } }
    void ok() { fails = 0; until = 0; }
};
