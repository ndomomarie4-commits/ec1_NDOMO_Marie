// montants.cpp -- EXERCICE 1 : A COMPLETER (lire montants.hpp, qui contient les specifications) 
#include "montants.hpp"

#include <limits>   // std::numeric_limits<std::int64_t>::max() donne le plus grand int64_

bool montantLigne(std::int64_t quantite, std::int64_t personnes, Montant prixUnitaire,
                  Montant& resultat, std::string& erreur)
{
    const std::int64_t MAX = std::numeric_limits<std::int64_t>::max();

    if (quantite <= 0)     { erreur = "quantite invalide";              return false; }
    if (personnes <= 0)    { erreur = "nombre de personnes invalide";   return false; }
    if (prixUnitaire <= 0) { erreur = "prix unitaire invalide";         return false; }

    // Depassement : on teste AVANT de multiplier
    if (quantite > MAX / personnes) { erreur = "depassement de capacite"; return false; }
    std::int64_t produit = quantite * personnes;
    if (produit > MAX / prixUnitaire) { erreur = "depassement de capacite"; return false; }

    resultat = produit * prixUnitaire;
    erreur.clear();
    return true;
}

Montant appliquerTaux(Montant base, std::int64_t tauxCentiemes)
{
    return (base * tauxCentiemes + 5000) / 10000;
}

Montant montantRemise(Montant htBrut, std::int64_t remiseCentiemes)
{
    return appliquerTaux(htBrut, remiseCentiemes);
}

Montant montantTVA(Montant htNet, bool exonere)
{
    if (exonere) return 0;
    return appliquerTaux(htNet, TAUX_TVA_CENTIEMES);
}
 