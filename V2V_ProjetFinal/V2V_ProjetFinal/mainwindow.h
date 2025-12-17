#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QRubberBand>
#include <QFileDialog>
#include <QElapsedTimer>
#include "Simulation.h"
class QTimer;

// Classe personnalisée pour gérer la sélection de zone
class CustomGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit CustomGraphicsView(QWidget *parent = nullptr);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QRubberBand *rubberBand;
    QPoint origin;
    bool isSelecting;
};
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    // Méthode pour la gestion du zoom avec la molette de la souris
    void wheelEvent(QWheelEvent *event) override;

    // Méthodes pour le zoom avant et arrière
    void zoomIn();
    void zoomOut();

    // Gestion des événements du clavier pour zoomer avec les touches
    void keyPressEvent(QKeyEvent *event) override;

    // Interface graphique
    void setupUI();

    // Variables membres
    QGraphicsScene *scene;
    CustomGraphicsView *mapView;
    QPushButton *loadOSMButton;
    QPushButton *loadVehiculesButton;
    QPushButton *zoomInButton;
    QPushButton *zoomOutButton;
    QPushButton *speedUpButton;
    QPushButton *slowButton;
    QPushButton *stopButton;
    QPushButton *resumeButton;

    Simulation *simulation;
    void loadOSMData();
    void chargerVehicules();
    void afficherCarte();
    void cycleSimulation();
    void accelerer();
    void ralentir();
    void stopSimulation();
    void resumeSimulation();
    QTimer *timer;
    QTimer *animationTimer;
    QElapsedTimer elapsedTimer;
};

#endif // MAINWINDOW_H
