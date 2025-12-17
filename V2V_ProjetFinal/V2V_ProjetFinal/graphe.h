#ifndef GRAPHE_H
#define GRAPHE_H
#include "noeud.h"
#include "arete.h"
#include <QMap>
#include <QVector>
#include <QString>
#include <QGraphicsScene>
class graphe
{
private:
    QMap<long long, noeud *> listeNoeuds; // Clé : ID du nœud
    QVector<arete *> listeAretes;
    QMap<long long, noeud *> listeNoeudsReferences;
    // QPointF geoToScene(double lon, double lat) const; // Conversion géographique en coordonnées scène
public:
    graphe();
    // Getters
    QMap<long long, noeud *> getListeNoeudsReferences() const;

    // Ajout
    void ajouteNoeud(noeud *node);
    void ajouteArete(arete *edge);
    noeud *getNoeudAleatoire() const;

    // Méthode pour charger un fichier OSM
    void chargerDepuisOSM(const QString &fichierOSM);

    void afficherGraphe(QGraphicsScene *scene) const;
    QRectF obtenirLimitesGeo() const;
};

#endif // GRAPHE_H
