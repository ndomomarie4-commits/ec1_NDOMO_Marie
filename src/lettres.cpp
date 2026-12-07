#include "lettres.hpp"
#include <cstdint>
#include <string>

namespace {

const char* const UNITES[20] = {
    "zero", "un", "deux", "trois", "quatre",
    "cinq", "six", "sept", "huit", "neuf",
    "dix", "onze", "douze", "treize", "quatorze",
    "quinze", "seize", "dix-sept", "dix-huit", "dix-neuf"
};

const char* const DIZAINES[10] = {
    "", "", "vingt", "trente", "quarante",
    "cinquante", "soixante", "", "", ""
};

// 1..99
// accord = true : le nombre est en fin de mot, donc "quatre-vingts"
std::string sousCent(int n, bool accord)
{
    if (n < 20)
        return UNITES[n];

    int d = n / 10;
    int u = n % 10;

    // 20 a 69
    if (d >= 2 && d <= 6) {
        std::string s = DIZAINES[d];

        if (u == 1)
            s += " et un";
        else if (u > 1)
            s += "-" + std::string(UNITES[u]);

        return s;
    }

    // 70 a 79
    if (d == 7) {
        std::string s = "soixante";

        if (u == 1)
            s += " et onze";
        else if (u == 0)
            s += "-dix";
        else
            s += "-" + std::string(UNITES[10 + u]);

        return s;
    }

    // 80 a 89
    if (d == 8) {
        std::string s = "quatre-vingt";

        if (u == 0) {
            if (accord)
                s += "s";
        } else {
            s += "-" + std::string(UNITES[u]);
        }

        return s;
    }

    // 90 a 99
    if (d == 9)
        return "quatre-vingt-" + std::string(UNITES[10 + u]);

    return "";
}

// 1..999
std::string sousMille(int n, bool accord)
{
    int c = n / 100;
    int r = n % 100;

    // Aucun chiffre des centaines
    if (c == 0)
        return sousCent(r, accord);

    // 100 a 199
    if (c == 1) {
        if (r == 0)
            return "cent";

        return "cent " + sousCent(r, accord);
    }

    // 200 a 999
    std::string resultat = UNITES[c] + std::string(" cent");

    // "cents" seulement si rien ne suit et que le nombre est en fin de mot
    if (r == 0 && accord)
        resultat += "s";

    if (r > 0)
        resultat += " " + sousCent(r, accord);

    return resultat;
}

} // namespace

std::string enLettres(std::int64_t n)
{
    if (n < 0) return "";
    if (n == 0) return "zero";
    if (n >= 1000000) return "";   // hors du domaine gere

    std::int64_t milliers = n / 1000;
    std::int64_t reste    = n % 1000;

    std::string s;

    if (milliers == 1) {
        s = "mille";
    } else if (milliers > 1) {
        // devant "mille" : pas de s (deux cent mille, quatre-vingt mille)
        s = sousMille(static_cast<int>(milliers), false) + " mille";
    }

    if (reste > 0) {
        if (!s.empty())
            s += " ";
        // en fin de nombre : accord (deux cents, quatre-vingts)
        s += sousMille(static_cast<int>(reste), true);
    }

    return s;
}

std::string montantEnLettres(Montant n)
{
    if (n < 0) return "";
    return enLettres(n) + ((n == 0 || n == 1) ? " franc CFA" : " francs CFA");
}