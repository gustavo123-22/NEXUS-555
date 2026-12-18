#include "i18n.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main() {
  using namespace i18n;
  const std::array<Lang, 4> languages{{Lang::EN, Lang::PT, Lang::ES, Lang::AR}};
  const std::array<Key, 3> keys{{Key::QuitTitle, Key::ProgWelcomeTitle, Key::ProgWelcome2}};
  const std::array<std::array<const char*, 3>, 4> expected{{
    {{"Exit Nexus?", "Welcome to Nexus Progress!", "Open Nexus every day to keep your streak"}},
    {{"Sair do Nexus?", "Bem-vindo ao Progresso do Nexus!", "Abra o Nexus todo dia para manter a sequência"}},
    {{"¿Salir de Nexus?", "¡Bienvenido al Progreso de Nexus!", "Abre Nexus cada día para mantener tu racha"}},
    {{"الخروج من Nexus؟", "مرحبًا بك في تقدم Nexus!", "افتح Nexus كل يوم للحفاظ على سلسلتك"}}
  }};
  for (std::size_t l = 0; l < languages.size(); ++l) {
    for (std::size_t k = 0; k < keys.size(); ++k) {
      if (std::string(get(languages[l], keys[k])) != expected[l][k]) {
        std::cerr << "Original dialog regression: language=" << l << " key=" << k << '\n';
        return 1;
      }
    }
    for (std::size_t k = 0; k < static_cast<std::size_t>(Key::Count); ++k) {
      std::string value(get(languages[l], static_cast<Key>(k)));
      std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
      });
      if (value.find("tube360") != std::string::npos) {
        std::cerr << "Old brand remains: language=" << l << " key=" << k << '\n';
        return 1;
      }
    }
  }
  const std::array<std::array<const char*, 2>, 9> direct{{
    {{"client/src/main.cpp", "gfx::text(g, ui::F_SMALL, \"NEXUS\", X, 200"}},
    {{"client/src/startup.hpp", "SDL_CreateWindow(\"Nexus\""}},
    {{"client/src/update/launcher_x360.cpp", "lang==i18n::Lang::AR ? \"Nexus\""}},
    {{"client/src/phone_search.hpp", "<title>Nexus</title>"}},
    {{"client/src/update/launcher.cpp", "tela inicio: Nexus – abrindo…"}},
    {{"site/src/i18n/en.json", "\"player_alt\": \"Nexus player showing football highlights\""}},
    {{"site/src/i18n/pt-BR.json", "\"player_alt\": \"Player do Nexus com melhores momentos de futebol\""}},
    {{"site/src/i18n/en.json", "\"title\": \"Updates from upstream Tube360.\""}},
    {{"site/src/i18n/pt-BR.json", "\"title\": \"Novidades do Tube360 original.\""}}
  }};
  for (const auto& check : direct) {
    std::ifstream file(check[0]);
    if (!file) {
      std::cerr << "Cannot read UI source: " << check[0] << '\n';
      return 1;
    }
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const auto pos = text.find(check[1]);
    if (pos == std::string::npos ||
        (std::string(check[0]) == "client/src/phone_search.hpp" &&
         text.find(check[1], pos + 1) == std::string::npos)) {
      std::cerr << "Direct UI brand regression: " << check[0] << '\n';
      return 1;
    }
  }
  std::cout << "PASS: 12 exact dialog translations; " << static_cast<std::size_t>(Key::Count)
            << " UI keys in each of 4 languages contain no old brand; direct UI labels checked\n";
}
