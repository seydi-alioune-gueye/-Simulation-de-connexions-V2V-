#include "Vehicule.h"
#include "noeud.h"
#include <QGraphicsPixmapItem>
#include <QtGlobal>
#include <QGraphicsEllipseItem>
#include <QRandomGenerator>
#include <unordered_set>
#include <QGraphicsPixmapItem>
#include <QGraphicsColorizeEffect>
#include <QColor>

Vehicule::Vehicule(int ident)
    : id{ident}, position{nullptr}, noeudCible{nullptr}, progressAnimation{1.0}, rayonTransmission{0}, vehiclesConnectes(), graphicItem{nullptr}, couvertureItem(nullptr)
{
    // Initialiser un rayon de transmission aléatoire entre 50 et 100 mètres
    rayonTransmission = QRandomGenerator::global()->bounded(50, 101);
}

int Vehicule::getId()
{
    return id;
}

noeud *Vehicule::getPosition() const
{
    return position;
}

void Vehicule::setPosition(noeud *val)
{
    position = val;
    noeudCible = nullptr;
    progressAnimation = 1.0;
}

void Vehicule::deplacerVers(noeud *cible)
{
    if (cible && position != cible)
    {
        noeudCible = cible;
        progressAnimation = 0.0;
    }
}

void Vehicule::updateAnimation(double deltaTime)
{
    if (noeudCible && progressAnimation < 1.0)
    {
        // Vitesse d'animation (ajustable, 0.5 = 2 secondes pour compléter)
        progressAnimation += deltaTime * 0.5;
        if (progressAnimation >= 1.0)
        {
            progressAnimation = 1.0;
            position = noeudCible;
            noeudCible = nullptr;
        }
    }
}

bool Vehicule::isAnimating() const
{
    return noeudCible != nullptr && progressAnimation < 1.0;
}

int Vehicule::getRayonTransmission() const
{
    return rayonTransmission;
}

void Vehicule::afficherDansScene(QGraphicsScene *scene)
{

    if (!graphicItem)
    {
        // Représenter le véhicule par un cercle PLUS GRAND
        QGraphicsEllipseItem *ellipse = new QGraphicsEllipseItem(-10, -10, 20, 20); // 20x20
        QColor couleur = QColor::fromHsv((id * 45) % 360, 255, 255);                // Saturation max
        ellipse->setBrush(QBrush(couleur));
        ellipse->setPen(QPen(Qt::black, 1)); // Bordure noire pour mieux voir
        ellipse->setZValue(3);
        graphicItem = ellipse;
        scene->addItem(graphicItem);
    }

    // Calculer la position interpolée pendant l'animation
    QPointF positionScene;
    if (noeudCible && progressAnimation < 1.0)
    {
        QPointF posDepart = position->geoToScene();
        QPointF posArrivee = noeudCible->geoToScene();
        positionScene = posDepart + (posArrivee - posDepart) * progressAnimation;
    }
    else
    {
        positionScene = position->geoToScene();
    }

    QSizeF svgSize = graphicItem->boundingRect().size();
    QPointF svgOffset(svgSize.width() * 0.5 * graphicItem->scale(), svgSize.height() * 0.5 * graphicItem->scale());
    graphicItem->setPos(positionScene - svgOffset);

    // Calculer le rayon de la couverture (convertir mètres -> unités de scène)
    double rayon = calculerRayonCouverture();
    double originX = 0.0, originY = 0.0, sceneScale = 1.0;
    noeud::getSceneTransform(originX, originY, sceneScale);
    double rayonScene = rayon * sceneScale;

    if (!couvertureItem)
    {
        // Créer une ellipse pour la zone de couverture (si elle n'existe pas)
        QColor couleurCouverture = QColor::fromHsv((id * 45) % 360, 255, 255);
        couvertureItem = new QGraphicsEllipseItem();
        couvertureItem->setBrush(QBrush(couleurCouverture, Qt::Dense4Pattern));
        couvertureItem->setPen(Qt::NoPen);
        couvertureItem->setOpacity(0.3);
        couvertureItem->setZValue(1);
        scene->addItem(couvertureItem); // Ajouter la zone de couverture à la scène
    }

    // Mettre à jour la position et la taille de la zone de couverture
    couvertureItem->setRect(
        positionScene.x() - rayonScene, positionScene.y() - rayonScene, rayonScene * 2, rayonScene * 2);
}

void Vehicule::connecteDe(int idVB)
{
    if (idVB == id || vehiclesConnectes.find(idVB) != vehiclesConnectes.end())
    {
        return; // Ne rien faire
    }
    vehiclesConnectes.insert(idVB); // Ajouter l'ID
}

void Vehicule::deconnecteDe(int idVB)
{
    vehiclesConnectes.erase(idVB); // Supprimer l'ID
}

bool Vehicule::estConnecteAvec(int idVB) const
{
    return vehiclesConnectes.find(idVB) != vehiclesConnectes.end();
}

// Calcul du rayon de couverture radio
double Vehicule::calculerRayonCouverture() const
{
    // Pour la simulation V2V on utilise un rayon de transmission fixé par véhicule
    // (conforme à l'énoncé : 100-500 m).
    return static_cast<double>(rayonTransmission);
}
