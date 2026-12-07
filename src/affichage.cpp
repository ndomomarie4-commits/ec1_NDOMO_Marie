#include "affichage.hpp"

#include "devis.hpp"   // validerLigne (exercice 4)

#include <cstdint>
#include <istream>
#include <string>
#include <vector>

namespace {

// Decoupe sur ';' en gardant les champs vides : "a;;b" -> {"a","","b"}
std::vector<std::string> decouperChamps(const std::string& s)
{
    std::vector<std::string> champs;
    std::string::size_type debut = 0;
    while (true) {
        std::string::size_type pos = s.find(';', debut);
        if (pos == std::string::npos) {
            champs.push_back(s.substr(debut));
            break;
        }
        champs.push_back(s.substr(debut, pos - debut));
        debut = pos + 1;
    }
    return champs;
}

} // namespace

// '-' facultatif, puis au moins un chiffre, rien d'autre. v inchange en cas d'echec.
bool lireEntier(const std::string& texte, std::int64_t& v)
{
    std::size_t i = 0;
    bool neg = false;

    if (!texte.empty() && texte[0] == '-') {
        neg = true;
        i = 1;
    }
    if (i >= texte.size())
        return false;                          // "" ou "-"

    // plus grande valeur absolue permise : 2^63 si negatif, 2^63 - 1 sinon
    const unsigned long long limite =
        neg ? 9223372036854775808ULL : 9223372036854775807ULL;

    unsigned long long acc = 0;
    for (std::size_t k = i; k < texte.size(); ++k) {
        char c = texte[k];
        if (c < '0' || c > '9')
            return false;                      // "12abc", " 12", "+5", "1e3", "0x10"...
        unsigned d = static_cast<unsigned>(c - '0');
        if (acc > (limite - d) / 10)           // acc*10 + d <= limite, sans deborder
            return false;
        acc = acc * 10 + d;
    }

    v = neg ? static_cast<std::int64_t>(0ULL - acc)
            : static_cast<std::int64_t>(acc);
    return true;
}

std::string formaterMontant(Montant m)
{
    bool neg = (m < 0);
    // valeur absolue en non signe : sans danger meme pour le plus petit int64_t
    unsigned long long u = neg ? 0ULL - static_cast<unsigned long long>(m)
                               : static_cast<unsigned long long>(m);

    std::string chiffres = std::to_string(u);
    std::string res;
    int cpt = 0;

    for (std::size_t i = chiffres.size(); i-- > 0; ) {
        if (cpt > 0 && cpt % 3 == 0)
            res.insert(res.begin(), ' ');
        res.insert(res.begin(), chiffres[i]);
        ++cpt;
    }
    return neg ? "-" + res : res;
}

std::string aDroite(const std::string& s, std::size_t largeur)
{
    if (s.size() >= largeur)
        return s;
    return std::string(largeur - s.size(), ' ') + s;
}

std::string aGauche(const std::string& s, std::size_t largeur)
{
    if (s.size() >= largeur)
        return s;
    return s + std::string(largeur - s.size(), ' ');
}

std::string afficherTotaux(const Totaux& t, bool exonere)
{
    std::string out;
    out += aGauche("Total HT brut", 22) + aDroite(formaterMontant(t.htBrut), 12) + "\n";
    out += aGauche("Remise", 22)        + aDroite(formaterMontant(-t.remise), 12) + "\n";
    out += aGauche("Net HT", 22)        + aDroite(formaterMontant(t.htNet), 12) + "\n";
    out += aGauche(exonere ? "TVA (exonere)" : "TVA 19,25 %", 22)
                                        + aDroite(formaterMontant(t.tva), 12) + "\n";
    out += aGauche("Total TTC", 22)     + aDroite(formaterMontant(t.ttc), 12) + "\n";
    return out;
}

bool lireDevis(std::istream& in, Devis& d, std::vector<std::string>& erreurs)
{
    d = Devis();
    erreurs.clear();

    bool clientDefini = false;
    std::string ligne;
    int n = 0;

    auto err = [&](const std::string& motif) {
        erreurs.push_back("ligne " + std::to_string(n) + " : " + motif);
    };

    while (std::getline(in, ligne)) {
        ++n;
        if (!ligne.empty() && ligne.back() == '\r')
            ligne.pop_back();

        if (ligne.empty() || ligne[0] == '#')
            continue;                          // comptee dans n, mais ignoree

        std::vector<std::string> c = decouperChamps(ligne);
        const std::string& mot = c[0];

        // "tout le reste de la ligne" apres le premier ';'
        std::string::size_type p = ligne.find(';');
        std::string reste = (p == std::string::npos) ? "" : ligne.substr(p + 1);

        if (mot == "CLIENT") {
            if (reste.empty()) { err("nom de client vide"); continue; }
            if (clientDefini)  { err("client deja defini"); continue; }
            d.client = reste;
            clientDefini = true;
        }
        else if (mot == "SECTION") {
            if (reste.empty()) { err("titre de section vide"); continue; }
            Section s;
            s.titre = reste;
            d.sections.push_back(s);
        }
        else if (mot == "FOURNITURE" || mot == "MAINOEUVRE") {
            if (c.size() != 5)      { err("nombre de champs incorrect (attendu 5)"); continue; }
            if (d.sections.empty()) { err("ligne hors section"); continue; }

            Ligne l;
            l.designation = c[1];
            std::int64_t q = 0, pers = 1, prix = 0;

            if (mot == "FOURNITURE") {
                // FOURNITURE;designation;unite;quantite;prix
                if (!lireEntier(c[3], q))    { err("entier invalide : '" + c[3] + "'"); continue; }
                if (!lireEntier(c[4], prix)) { err("entier invalide : '" + c[4] + "'"); continue; }
                l.genre = Genre::Fourniture;
                l.unite = c[2];
                pers = 1;
            } else {
                // MAINOEUVRE;designation;jours;personnes;prix_jour
                if (!lireEntier(c[2], q))    { err("entier invalide : '" + c[2] + "'"); continue; }
                if (!lireEntier(c[3], pers)) { err("entier invalide : '" + c[3] + "'"); continue; }
                if (!lireEntier(c[4], prix)) { err("entier invalide : '" + c[4] + "'"); continue; }
                l.genre = Genre::MainOeuvre;
                l.unite = "j";
            }
            l.quantite = q;
            l.personnes = pers;
            l.prixUnitaire = prix;

            std::string motif;
            if (!validerLigne(l, motif)) { err(motif); continue; }

            d.sections.back().lignes.push_back(l);
        }
        else if (mot == "REMISE") {
            if (c.size() != 2) { err("nombre de champs incorrect (attendu 2)"); continue; }
            std::int64_t r = 0;
            if (!lireEntier(c[1], r))  { err("entier invalide : '" + c[1] + "'"); continue; }
            if (r < 0 || r > TAUX_MAX_CENTIEMES) { err("remise invalide"); continue; }
            d.remiseCentiemes = r;
        }
        else if (mot == "TVA") {
            if (reste == "OUI")      d.exonere = false;
            else if (reste == "NON") d.exonere = true;
            else                     err("valeur TVA invalide (OUI ou NON)");
        }
        else {
            err("mot-cle inconnu : " + mot);
        }
    }

    return erreurs.empty();
}