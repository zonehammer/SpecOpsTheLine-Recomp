// Neutral wording: the game's text without the console's names, in every language on the disc.
//
// All its text is in SRGame\CookedXenon\Coalesced_<INT|DEU|ITA>.bin with its settings: the number
// of files; for each its name and number of sections; for each its name and number of lines; for
// each a key and a value. Numbers are big-endian, a text is minus its length and
// little-endian UTF-16, a zero at the end included (or its length and Latin-1; this disc has none). When the game opens one, we write a
// changed copy to <hdd>\words and it reads that. The disc's file is never touched.
//
// Xbox360TOC.txt holds the files' sizes and the game goes by them, so the copy is made exactly as
// long: what the new words save is put behind a message of the developers' tools that never shows.
// SOTL_NO_DATA_PATCH=1 leaves the game its own file.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "sotl_words.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace sotl::words
{
    namespace
    {
        // Whole messages, by their key: English, German, Italian.
        struct Message { const char* key; const char* text[3]; };
        const Message kMessages[] = {
            { "ChangeSaveDevice_Label", { "SAVE LOCATION", "SPEICHERORT", "POSIZIONE DEI SALVATAGGI" } },
            { "DLCStorageRemoved_Message",
              { "The downloadable content needed for this is no longer there. You will now be returned to the main menu.",
                "Die erforderlichen Inhalte zum Herunterladen sind nicht mehr vorhanden. Du kehrst nun zum Hauptmenü zurück.",
                "Il contenuto scaricabile richiesto non è più disponibile. Verrai riportato al menu principale." } },
            { "ProfileNotSavedWarning_MessageDefault_Xbox",
              { "Your profile can no longer be reached. If you continue, it will not be saved.",
                "Dein Profil ist nicht mehr erreichbar. Wenn du fortfährst, wird es nicht gespeichert.",
                "Il profilo non è più accessibile. Se continui non verrà salvato." } },
            { "ProfileNotSavedWarning_MessageSettings_Xbox",
              { "Your profile can no longer be reached. If you continue, your settings will not be saved. Retry?",
                "Dein Profil ist nicht mehr erreichbar. Wenn du fortfährst, werden deine Einstellungen nicht gespeichert. Erneut versuchen?",
                "Il profilo non è più accessibile. Se continui le impostazioni non verranno salvate. Riprovare?" } },
            { "ProfileNotSavedWarning_StorageFull_Xbox",
              { "Your profile can't be saved. Please free up some space.",
                "Dein Profil kann nicht gespeichert werden. Bitte schaffe etwas Speicherplatz.",
                "Impossibile salvare il profilo. Libera un po' di spazio." } },
            { "StorageDeviceFull_Message",
              { "There is no room left to save your checkpoint. Do you want to choose where to save now?",
                "Es ist kein Platz mehr, um deinen Kontrollpunkt zu speichern. Möchtest du jetzt einen Speicherort auswählen?",
                "Non c'è più spazio per salvare il checkpoint. Vuoi scegliere ora dove salvare?" } },
            { "StorageDeviceReselect_Message",
              { "You have not chosen where to save. You need to do so to keep your progress. Do you want to choose now?",
                "Du hast keinen Speicherort ausgewählt. Du brauchst einen, um deinen Fortschritt zu speichern. Willst du jetzt einen auswählen?",
                "Non hai scelto dove salvare. Devi farlo per conservare i progressi di gioco. Vuoi scegliere ora?" } },
            { "StorageDeviceUnavailable_Message",
              { "The place your game is saved to can't be reached, so your checkpoint cannot be saved. Do you want to choose another now?",
                "Dein Speicherort ist nicht erreichbar, dein Kontrollpunkt kann nicht gespeichert werden. Möchtest du jetzt einen anderen auswählen?",
                "La posizione dei salvataggi non è accessibile e il checkpoint non può essere salvato. Vuoi sceglierne un'altra ora?" } },
            { "StorageDeviceValidateSelection_Message",
              { "If there is any save data there already, it will be overwritten. Are you sure you want to continue?",
                "Falls dort bereits Speicherdaten vorhanden sind, werden sie überschrieben. Möchtest du fortfahren?",
                "Eventuali dati già salvati verranno sovrascritti. Sei sicuro di voler continuare?" } },
            { "NoStorageDeviceSelected_Message",
              { "You haven't chosen where to save! Your progress will not be saved.",
                "Du hast keinen Speicherort ausgewählt. Dein Fortschritt wird nicht gespeichert.",
                "Non hai scelto dove salvare! I progressi di gioco non verranno salvati." } },
        };

        // Phrases anywhere in a value, in this order.
        const char* const kEnglish[][2] = {
            { "an Xbox LIVE Party", "a party" }, { "INVITE Xbox LIVE Party", "INVITE PARTY" }, { "FIND Xbox LIVE Party", "FIND PARTY" }, { "Xbox LIVE Party", "party" },
            { "Windows Live Party", "party" }, { "an Xbox LIVE session", "an online session" }, { "a Windows LIVE session", "an online session" },
            { "the Xbox LIVE Marketplace", "the online store" }, { "the Xbox LIVE menu", "the online menu" }, { "Your connection to Xbox LIVE", "Your online connection" },
            { "access Xbox LIVE functionality", "use online features" }, { "access Xbox LIVE gameplay features", "use online features" },
            { "signed into Xbox LIVE", "signed in" }, { "connect to Xbox LIVE", "connect to the online service" },
            { "the Xbox 360 Controller Layout", "the controller layout" }, { "Your gamer profile", "Your profile" }, { "a Xbox Live Gold membership", "an online membership" },
        };
        const char* const kGerman[][2] = {
            { "Xbox LIVE Party FINDEN", "PARTY FINDEN" }, { "Xbox LIVE Party EINLADEN", "PARTY EINLADEN" }, { "Xbox LIVE Party", "Party" }, { "Windows Live Party", "Party" },
            { "zum Xbox LIVE Marktplatz", "zum Online-Shop" }, { "den Xbox LIVE-Marktplatz", "den Online-Shop" }, { "Xbox LIVE-Spielfunktionen", "Online-Funktionen" },
            { "Xbox LIVE-Funktionen", "Online-Funktionen" }, { "bei Xbox LIVE angemeldet", "angemeldet" }, { "Deine Verbindung zu Xbox LIVE", "Deine Online-Verbindung" },
            { "Verbindungsaufbau zu Xbox LIVE", "Online-Verbindungsaufbau" }, { "ins Xbox LIVE-Men", "ins Online-Men" }, { "Xbox LIVE-Sitzung", "Online-Sitzung" },
            { "Windows LIVE-Sitzung", "Online-Sitzung" }, { "Die Xbox 360 Controllerbelegung", "Die Controllerbelegung" }, { "Dein Spielerprofil", "Dein Profil" },
        };
        const char* const kItalian[][2] = {
            { "TROVA Party Xbox LIVE", "TROVA PARTY" }, { "INVITA Party Xbox LIVE", "INVITA PARTY" }, { "Party Xbox LIVE", "party" }, { "Party Windows Live", "party" },
            { "al Marketplace Xbox LIVE", "al negozio online" }, { "La connessione a Xbox LIVE", "La connessione online" }, { "di gioco di Xbox LIVE", "di gioco online" },
            { "alle funzioni Xbox LIVE", "alle funzioni online" }, { "connesso a Xbox LIVE", "connesso" }, { "connettersi a Xbox LIVE", "connettersi al servizio online" },
            { "al menu Xbox LIVE", "al menu online" }, { "sessione Xbox LIVE", "sessione online" }, { "sessione Windows LIVE", "sessione online" },
            { "i comandi del Controller Xbox 360", "i comandi del controller" }, { "Controller Xbox 360", "Controller" }, { "profilo giocatore", "profilo" },
        };
        const char* const kRest[][2] = { { "Xbox 360 Controller", "Controller" }, { "Xbox LIVE", "ONLINE" }, { "WINDOWS LIVE", "ONLINE" } };
        const char* const kPlayer[3][2] = { { "PLAYER", "Player" }, { "SPIELER", "Spieler" }, { "GIOCATORE", "Giocatore" } };   // GAMERTAG, Gamertag

        struct Reader
        {
            const std::string& d;
            size_t p = 0;
            bool ok = true;
            int32_t Number()
            {
                if (p + 4 > d.size())
                    return ok = false, 0;
                const auto* b = reinterpret_cast<const uint8_t*>(&d[p]);
                p += 4;
                return int32_t(uint32_t(b[0]) << 24 | uint32_t(b[1]) << 16 | uint32_t(b[2]) << 8 | b[3]);
            }
            // The text's own bytes, its length included.
            std::string Text()
            {
                const size_t start = p;
                const int64_t n = Number(), bytes = n < 0 ? -n * 2 : n;
                if (!ok || bytes > int64_t(d.size() - p))
                    return ok = false, std::string();
                p += size_t(bytes);
                return d.substr(start, p - start);
            }
        };
        void Number(std::string& out, int32_t v)
        {
            for (int s = 24; s >= 0; s -= 8)
                out.push_back(char(uint32_t(v) >> s));
        }
        std::u16string Decode(const std::string& raw)
        {
            std::u16string s;
            if (raw.size() <= 4)
                return s;
            if (raw[0] & 0x80)
                for (size_t i = 4; i + 1 < raw.size(); i += 2)
                    s.push_back(char16_t(uint8_t(raw[i]) | uint8_t(raw[i + 1]) << 8));
            else
                for (size_t i = 4; i < raw.size(); i++)
                    s.push_back(char16_t(uint8_t(raw[i])));
            while (!s.empty() && !s.back())
                s.pop_back();
            return s;
        }
        std::string Encode(const std::u16string& s)
        {
            std::string out;
            Number(out, -int32_t(s.size() + 1));
            for (size_t i = 0; i <= s.size(); i++)
            {
                const char16_t c = i < s.size() ? s[i] : 0;
                out.push_back(char(c & 0xFF));
                out.push_back(char(c >> 8));
            }
            return out;
        }
        std::u16string Wide(const char* utf8)   // two bytes at most: this file's texts
        {
            std::u16string s;
            for (auto* p = reinterpret_cast<const uint8_t*>(utf8); *p; p++)
                s.push_back(*p < 0x80 ? char16_t(*p) : char16_t((*p & 31) << 6 | (*++p & 63)));
            return s;
        }
        int Swap(std::u16string& s, const char* from, const char* to)
        {
            const std::u16string a = Wide(from), b = Wide(to);
            int n = 0;
            for (size_t at = 0; (at = s.find(a, at)) != std::u16string::npos; at += b.size(), n++)
                s.replace(at, a.size(), b);
            return n;
        }

        // The changed file, or nothing if it isn't what we know.
        std::string Change(const std::string& in, int language, int& changed)
        {
            Reader r{ in };
            std::string out, spare;
            out.reserve(in.size());
            size_t spareAt = 0;
            const int files = r.Number();
            Number(out, files);
            for (int f = 0; f < files && r.ok; f++)
            {
                const std::string file = r.Text();
                out += file;
                std::u16string name = Decode(file);
                for (auto& c : name)
                    c = c >= u'A' && c <= u'Z' ? char16_t(c + 32) : c;
                const bool settings = name.size() > 4 && name.compare(name.size() - 4, 4, u".ini") == 0;
                const int sections = r.Number();
                Number(out, sections);
                for (int s = 0; s < sections && r.ok; s++)
                {
                    const std::string section = r.Text();
                    out += section;
                    const bool device = Decode(section).rfind(u"ChangeSaveDevice", 0) == 0;
                    const int lines = r.Number();
                    Number(out, lines);
                    for (int l = 0; l < lines && r.ok; l++)
                    {
                        const std::string key = r.Text(), value = r.Text();
                        out += key;
                        if (settings)
                        {
                            out += value;
                            continue;
                        }
                        const std::u16string k = Decode(key);
                        if (!spareAt && k == u"Xbox360SupportNotLoaded")
                        {
                            spareAt = out.size();
                            spare = value;
                        }
                        std::u16string v = Decode(value);
                        int n = 0;
                        for (auto& m : kMessages)
                            if (k == Wide(m.key) || (device && k == u"FriendlyName" && &m == kMessages))
                            {
                                v = Wide(m.text[language]);
                                n++;
                                break;
                            }
                        if (v.find(u"Fonts:") == std::u16string::npos && spareAt != out.size())
                        {
                            auto all = [&](auto& list) { for (auto& e : list) n += Swap(v, e[0], e[1]); };
                            language == 0 ? all(kEnglish) : language == 1 ? all(kGerman) : all(kItalian);
                            all(kRest);
                            n += Swap(v, "GAMERTAG", kPlayer[language][0]) + Swap(v, "Gamertag", kPlayer[language][1]);
                        }
                        out += n ? Encode(v) : value;
                        changed += n > 0;
                    }
                }
            }
            if (!r.ok || r.p != in.size() || !spareAt || out.size() > in.size())
                return {};
            const std::string longer = Encode(Decode(spare) + std::u16string((in.size() - out.size()) / 2, u' '));
            if (out.size() - spare.size() + longer.size() != in.size())
                return {};
            out.replace(spareAt, spare.size(), longer);
            return out;
        }
    }

    fs::path Copy(const fs::path& host, const fs::path& folder)
    {
        static const bool s_off = std::getenv("SOTL_NO_DATA_PATCH") != nullptr;
        std::string name = host.filename().string();
        for (auto& c : name)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        const int language = name == "coalesced_int.bin" ? 0 : name == "coalesced_deu.bin" ? 1 : name == "coalesced_ita.bin" ? 2 : -1;
        if (s_off || language < 0)
            return host;
        static std::mutex s_lock;
        static std::map<fs::path, fs::path> s_made;
        std::lock_guard lock(s_lock);
        auto [it, fresh] = s_made.try_emplace(host, host);
        if (!fresh)
            return it->second;
        std::ifstream f(host, std::ios::binary);
        const std::string in((std::istreambuf_iterator<char>(f)), {});
        int changed = 0;
        const std::string out = in.empty() ? std::string() : Change(in, language, changed);
        if (out.size() != in.size() || out.empty())
        {
            Log("Words: %s isn't as expected, left as it is", name.c_str());
            return host;
        }
        std::error_code ec;
        fs::create_directories(folder, ec);
        const fs::path copy = folder / name;
        {
            std::ofstream o(copy, std::ios::binary | std::ios::trunc);
            o.write(out.data(), std::streamsize(out.size()));
            if (!o.flush())
            {
                Log("Words: could not write %s, the game's own text is used", copy.string().c_str());
                return host;
            }
        }
        Log("Words: %d texts in %s without the console's names", changed, name.c_str());
        return it->second = copy;
    }
}
#endif
