#ifndef ARETE_H
#define ARETE_H
#include "noeud.h"
#include <QString>

class arete
{
private:
    noeud *debut;
    noeud *fin;
    QString id;   // ID de l'arête provenant de OSM
    QString type; // Type de route (autoroute, nationale, etc.)
    double poids;

public:
    arete(noeud *debut = nullptr, noeud *fin = nullptr);
    // Getters
    noeud *getDebut() const;
    noeud *getFin() const;
    // Calcul de distance en projection Lambert 93
    double getDistanceLambert93() const;
    void setType(const QString &newType);
    void setPoids(double p);
};

#endif // ARETE_H
