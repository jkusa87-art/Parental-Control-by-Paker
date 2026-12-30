#pragma once
// Lista banerów z banners.json (wspólna dla programów Paker). Napisy w UTF-8.
#include <string>
#include <vector>

struct Banner {
    std::string id, title, text, url, icon, image; // icon i image: ścieżki na naszej stronie, puste = brak
};

#define PAKER_SITE "https://pakersoft.com/"

// false = to nie jest lista banerów; true z pustą listą = baner wyłączony
bool parseBanners(const std::string &json, const std::string &platform, const std::string &me, const std::string &lang, std::vector<Banner> &out);
// nazwa pliku w pamięci podręcznej (bez katalogów)
std::string cacheName(const std::string &path);
