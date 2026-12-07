// numeros.cpp -- EXERCICE 2 : A COMPLETER (lire numeros.hpp, qui contient les specifications)
// numeros.cpp
#include "numeros.hpp"

#include <cctype>
#include <string>
#include <vector>

namespace {

// decoupage.
std::vector<std::string> decouper(const std::string& s)
{
    std::vector<std::string> morceaux;
    std::size_t debut = 0;
    while (true) {
        std::size_t pos = s.find('-', debut);
        if (pos == std::string::npos) {
            morceaux.push_back(s.substr(debut));
            break;
        }
        morceaux.push_back(s.substr(debut, pos - debut));
        debut = pos + 1;
    }
    return morceaux;
}

// Vrai si la chaine est non vide et ne contient que des chiffres.
bool tousChiffres(const std::string& s)
{
    if (s.empty()) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

bool typeValide(const std::string& t)
{
    return t == "DEV" || t == "FAC" || t == "AV";
}

} 

std::string genererNumero(const std::string& type, int annee, int sequence)
{
    if (!typeValide(type)) return "";
    if (annee < 2000 || annee > 2999) return "";
    if (sequence < 1 || sequence > 999999) return "";

    std::string seq = std::to_string(sequence);
    if (seq.size() < 4) seq = std::string(4 - seq.size(), '0') + seq;

    return type + "-" + std::to_string(annee) + "-" + seq;
}

bool analyserNumero(const std::string& texte, std::string& type, int& annee, int& sequence,
                    std::string& erreur)
{
    std::vector<std::string> l = decouper(texte);

    if (l.size() != 3) { erreur = "format invalide"; return false; }

    if (!typeValide(l[0])) { erreur = "type inconnu"; return false; }

    if (l[1].size() != 4 || !tousChiffres(l[1])) { erreur = "annee invalide"; return false; }
    int a = std::stoi(l[1]);
    if (a < 2000 || a > 2999) { erreur = "annee invalide"; return false; }

    if (!tousChiffres(l[2]) || l[2].size() < 4 || l[2].size() > 9) {
        erreur = "sequence invalide";
        return false;
    }
    int s = std::stoi(l[2]);   // au plus 9 chiffres : tient dans un int
    if (s < 1) { erreur = "sequence invalide"; return false; }

    // Tout est valid.
    type = l[0];
    annee = a;
    sequence = s;
    erreur.clear();
    return true;
}

bool sansTrou(const std::vector<std::string>& numeros, std::string& erreur)
{
    erreur.clear();
    if (numeros.empty()) return true;

    std::string type0;
    int annee0 = 0;
    int attendu = 1;

    for (std::size_t i = 0; i < numeros.size(); ++i) {
        std::string t, motif;
        int a = 0, s = 0;

        if (!analyserNumero(numeros[i], t, a, s, motif)) {
            erreur = "numero invalide : " + numeros[i] + " (" + motif + ")";
            return false;
        }
        if (i == 0) {
            type0 = t;
            annee0 = a;
        } else if (t != type0 || a != annee0) {
            erreur = "type ou annee different : " + numeros[i];
            return false;
        }
        if (s > attendu) { erreur = "trou avant : " + numeros[i]; return false; }
        if (s < attendu) { erreur = "doublon ou desordre : " + numeros[i]; return false; }

        ++attendu;
    }
    return true;
}