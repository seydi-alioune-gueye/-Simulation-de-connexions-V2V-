#ifndef VEHICULE_H
#define VEHICULE_H
#include "noeud.h"
#include <QPoint>
#include <QGraphicsScene>
#include <unordered_set>
class Simulation;
class Vehicule
{
    friend class Simulation;

public:
    Vehicule();
    Vehicule(int ident);
    int getId();
    noeud *getPosition() const;
    void setPosition(noeud *val);
    void deplacerVers(noeud *cible);
    void updateAnimation(double deltaTime);
    bool isAnimating() const;
    void connecteDe(int idVB);            // Connecter ? un autre v?hicule
    void deconnecteDe(int idVB);          // D?connecter
    bool estConnecteAvec(int idVB) const; // Verifier la connection entre deux v?hicules
    void afficherDansScene(QGraphicsScene *scene);
    // Méthode pour calculer la couverture radio
    double calculerRayonCouverture() const;
    int getRayonTransmission() const;

private:
    int id;
    noeud *position;
    noeud *noeudCible;        // Noeud de destination pour l'animation
    double progressAnimation; // Progression de l'animation (0.0 à 1.0)
    int rayonTransmission;    // en mètres
    // liste des v?hicules ? qui il s'est connect?
    std::unordered_set<int> vehiclesConnectes;
    QGraphicsItem *graphicItem;                     // Élément graphique associé
    QGraphicsEllipseItem *couvertureItem = nullptr; // Objet graphique pour la zone de couverture
};

#endif // VEHICULE_H
