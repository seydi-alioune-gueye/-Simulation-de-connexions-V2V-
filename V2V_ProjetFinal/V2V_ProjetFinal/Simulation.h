#ifndef SIMULATION_H_INCLUDED
#define SIMULATION_H_INCLUDED
#include "graphe.h"
#include "Vehicule.h"
#include <QGraphicsScene>
#include <QGraphicsLineItem>
class MainWindow;
class Simulation
{
private:
    friend class MainWindow;
    int vitesseSimulation;

public:
    int nombreVehicules;
    graphe *grapheInstance;
    QVector<Vehicule *> vehicules;
    QVector<QGraphicsLineItem *> lignesConnexion;

    Simulation(int nbVehicules);
    ~Simulation(); // Destructeur
    void affichage(QGraphicsScene *scene);
    void initialiserVehicules(); // Initialiser les véhicules
    void deplacerVehicules();
    void updateAnimations(double deltaTime);
    void mettreAJourConnexions(QGraphicsScene *scene);
    int getVitesseSimulation() const;
    void accelerer();
    void ralentir();
};

#endif // SIMULATION_H_INCLUDED
