#include "Simulation.h"
#include <QDebug>
#include <QPen>
#include <cmath>
#include <unordered_map>
#include <QRandomGenerator>

Simulation::Simulation(int nbVehicules)
    : vitesseSimulation(2000), nombreVehicules(nbVehicules), grapheInstance(nullptr)
{
    grapheInstance = new graphe();
}

Simulation::~Simulation()
{
    for (auto *vehicule : vehicules)
    {
        delete vehicule;
    }
    vehicules.clear();
    for (auto *ligne : lignesConnexion)
    {
        delete ligne;
    }
    lignesConnexion.clear();
    delete grapheInstance;
}

void Simulation::accelerer()
{
    if (vitesseSimulation > 500)
    {
        vitesseSimulation -= 500;
    }
}

void Simulation::ralentir()
{
    if (vitesseSimulation < 5000)
    {
        vitesseSimulation += 500;
    }
}

int Simulation::getVitesseSimulation() const
{
    return vitesseSimulation;
}

void Simulation::initialiserVehicules()
{
    for (int i = 0; i < nombreVehicules; ++i)
    {
        noeud *depart = grapheInstance->getNoeudAleatoire();
        if (depart)
        {
            Vehicule *v = new Vehicule(i);
            v->setPosition(depart);
            vehicules.append(v);
        }
    }
}

void Simulation::deplacerVehicules()
{
    for (auto *vehicule : vehicules)
    {
        if (!vehicule)
            continue;
        // Seulement choisir une nouvelle destination si le véhicule n'est pas en train de se déplacer
        if (!vehicule->isAnimating())
        {
            noeud *noeudActuel = vehicule->getPosition();
            if (!noeudActuel)
                continue;
            const QVector<noeud *> voisins = noeudActuel->getNoeudsVoisins();
            if (!voisins.isEmpty())
            {
                int index = QRandomGenerator::global()->bounded(voisins.size());
                noeud *prochainNoeud = voisins[index];
                vehicule->deplacerVers(prochainNoeud);
            }
        }
    }
}

void Simulation::mettreAJourConnexions(QGraphicsScene *scene)
{
    // Supprimer les anciennes lignes
    for (auto *ligne : lignesConnexion)
    {
        scene->removeItem(ligne);
        delete ligne;
    }
    lignesConnexion.clear();

    // Réinitialiser toutes les connexions des véhicules
    for (auto *v : vehicules)
    {
        if (v)
            v->vehiclesConnectes.clear();
    }

    // Récupérer les paramètres de transformation
    double originX = 0.0, originY = 0.0, sceneScale = 1.0;
    noeud::getSceneTransform(originX, originY, sceneScale);
    // Taille de cellule basée sur le rayon max possible (100m * 2 pour couvrir le diamètre)
    const double cellSize = std::max(100.0, 2.0 * 100.0 * sceneScale);

    // Limiter l'affichage des connexions pour grandes simulations
    const int MAX_CONNECTIONS_DISPLAY = 1000;
    const bool limitConnections = (vehicules.size() > 200);

    // Structure pour les clés de cellules
    struct CellKey
    {
        int x, y;
        bool operator==(const CellKey &other) const
        {
            return x == other.x && y == other.y;
        }
    };

    // Fonction de hachage pour CellKey
    struct CellKeyHash
    {
        std::size_t operator()(const CellKey &k) const
        {
            return std::hash<int>()(k.x) ^ (std::hash<int>()(k.y) << 1);
        }
    };

    // Grille de hachage spatial
    std::unordered_map<CellKey, QVector<Vehicule *>, CellKeyHash> grid;

    // Remplir la grille
    for (auto *v : vehicules)
    {
        if (!v || !v->getPosition())
            continue;
        QPointF pos = v->getPosition()->geoToScene();
        CellKey key{static_cast<int>(pos.x() / cellSize),
                    static_cast<int>(pos.y() / cellSize)};
        grid[key].append(v);
    }

    // Compteur de connexions
    int connectionCount = 0;

    // Parcourir chaque cellule
    for (const auto &[key, cellVehicles] : grid)
    {
        if (limitConnections && connectionCount >= MAX_CONNECTIONS_DISPLAY)
            break;

        // Voisinage 3×3
        for (int dx = -1; dx <= 1; ++dx)
        {
            for (int dy = -1; dy <= 1; ++dy)
            {
                if (limitConnections && connectionCount >= MAX_CONNECTIONS_DISPLAY)
                    break;

                CellKey neighborKey{key.x + dx, key.y + dy};
                auto it = grid.find(neighborKey);
                if (it == grid.end())
                    continue;

                const QVector<Vehicule *> &neighborVehicles = it->second;

                // Comparer les véhicules
                for (auto *v1 : cellVehicles)
                {
                    if (!v1 || !v1->getPosition())
                        continue;
                    QPointF pos1 = v1->getPosition()->geoToScene();

                    for (auto *v2 : neighborVehicles)
                    {
                        if (v1 >= v2 || !v2 || !v2->getPosition())
                            continue;

                        QPointF pos2 = v2->getPosition()->geoToScene();
                        double dx = pos1.x() - pos2.x();
                        double dy = pos1.y() - pos2.y();
                        double distSq = dx * dx + dy * dy;

                        // Calculer la somme des rayons de transmission (en unités de scène)
                        double rayon1 = v1->getRayonTransmission() * sceneScale;
                        double rayon2 = v2->getRayonTransmission() * sceneScale;
                        double sommeRayons = rayon1 + rayon2;
                        double sommeRayonsSq = sommeRayons * sommeRayons;

                        // Connexion si les zones de transmission se chevauchent
                        if (distSq <= sommeRayonsSq)
                        {
                            if (limitConnections && connectionCount >= MAX_CONNECTIONS_DISPLAY)
                                break;

                            // Enregistrer la connexion dans les deux véhicules
                            v1->connecteDe(v2->getId());
                            v2->connecteDe(v1->getId());

                            QGraphicsLineItem *ligne = new QGraphicsLineItem(pos1.x(), pos1.y(), pos2.x(), pos2.y());
                            QPen pen(QColor(255, 0, 0), 2.5); // Rouge vif, épaisseur 2.5
                            pen.setCapStyle(Qt::RoundCap);
                            ligne->setPen(pen);
                            ligne->setZValue(2); // Au-dessus de la carte mais sous les véhicules
                            scene->addItem(ligne);
                            lignesConnexion.append(ligne);
                            connectionCount++;
                        }
                    }
                }
            }
        }
    }
}

void Simulation::updateAnimations(double deltaTime)
{
    for (auto *vehicule : vehicules)
    {
        if (vehicule)
            vehicule->updateAnimation(deltaTime);
    }
}

void Simulation::affichage(QGraphicsScene *scene)
{
    for (auto *vehicule : vehicules)
    {
        if (vehicule)
            vehicule->afficherDansScene(scene);
    }
}
