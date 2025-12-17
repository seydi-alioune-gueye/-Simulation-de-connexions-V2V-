#include "arete.h"
#include <cmath>

arete::arete(noeud *debut, noeud *fin)
    : debut(debut), fin(fin), id(""), type(""), poids(0.0) {}

noeud *arete::getDebut() const
{
    return debut;
}

noeud *arete::getFin() const
{
    return fin;
}

void arete::setType(const QString &newType)
{
    type = newType;
}

void arete::setPoids(double p)
{
    poids = p;
}

// Calcul de la distance en projection Lambert 93
double arete::getDistanceLambert93() const
{
    if (!debut || !fin)
        return 0.0;

    double x1 = debut->X_lambert93();
    double y1 = debut->Y_lambert93();
    double x2 = fin->X_lambert93();
    double y2 = fin->Y_lambert93();

    return sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2));
}
