#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <algorithm>
#include <QMessageBox>
#include <QFile>
#include <QXmlStreamReader>
#include <QGraphicsLineItem>
#include <QPen>
#include <QFileDialog>
#include <QInputDialog>
#include <QKeyEvent>
#include <QDebug>
#include "graphe.h"
#include "Vehicule.h"
#include <QTimer>
#include <QElapsedTimer>

// ========== CustomGraphicsView : Vue avec sélection de zone ==========
CustomGraphicsView::CustomGraphicsView(QWidget *parent)
    : QGraphicsView(parent), rubberBand(nullptr), isSelecting(false)
{
    setDragMode(QGraphicsView::NoDrag);
    setMouseTracking(true);
}

void CustomGraphicsView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        origin = event->pos();
        if (!rubberBand)
            rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
        rubberBand->setGeometry(QRect(origin, QSize()));
        rubberBand->show();
        isSelecting = true;

        qDebug() << "========== SÉLECTION DE ZONE DÉMARRÉE ==========";
        qDebug() << "Position souris (vue):" << origin;
        qDebug() << "Position souris (scène):" << mapToScene(origin);
    }
    QGraphicsView::mousePressEvent(event);
}

void CustomGraphicsView::mouseMoveEvent(QMouseEvent *event)
{
    if (isSelecting && rubberBand)
    {
        rubberBand->setGeometry(QRect(origin, event->pos()).normalized());
    }
    QGraphicsView::mouseMoveEvent(event);
}

void CustomGraphicsView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && isSelecting && rubberBand)
    {
        QRect selectionRect = rubberBand->geometry();
        rubberBand->hide();
        isSelecting = false;

        // Convertir rectangle de vue en rectangle de scène
        QPointF topLeft = mapToScene(selectionRect.topLeft());
        QPointF bottomRight = mapToScene(selectionRect.bottomRight());
        QRectF sceneRect(topLeft, bottomRight);

        qDebug() << "========== ZOOM SUR ZONE SÉLECTIONNÉE ==========";
        qDebug() << "Rectangle sélection (vue):" << selectionRect;
        qDebug() << "Rectangle sélection (scène):" << sceneRect;
        qDebug() << "Largeur scène:" << sceneRect.width() << "Hauteur:" << sceneRect.height();

        // Zoomer sur la zone sélectionnée si assez grande
        if (selectionRect.width() > 20 && selectionRect.height() > 20)
        {
            fitInView(sceneRect, Qt::KeepAspectRatio);
            qDebug() << "✓ ZOOM APPLIQUÉ sur la zone sélectionnée";
            qDebug() << "Transform après zoom:" << transform();
        }
        else
        {
            qDebug() << "✗ Zone trop petite, zoom annulé";
        }
        qDebug() << "================================================";
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void CustomGraphicsView::mouseDoubleClickEvent(QMouseEvent *event)
{
    QPointF scenePos = mapToScene(event->pos());

    qDebug() << "========== DOUBLE-CLIC ZOOM ==========";
    qDebug() << "Position double-clic (vue):" << event->pos();
    qDebug() << "Position double-clic (scène):" << scenePos;

    // Créer une zone de 500x500 unités de scène autour du clic
    double zoomSize = 500.0;
    QRectF zoomRect(scenePos.x() - zoomSize / 2, scenePos.y() - zoomSize / 2, zoomSize, zoomSize);

    qDebug() << "Zone de zoom:" << zoomRect;
    fitInView(zoomRect, Qt::KeepAspectRatio);
    qDebug() << "✓ ZOOM APPLIQUÉ (double-clic)";
    qDebug() << "Transform après zoom:" << transform();
    qDebug() << "======================================";

    QGraphicsView::mouseDoubleClickEvent(event);
}

// ========== MainWindow ==========

// Constructeur

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), timer(new QTimer(this)), animationTimer(nullptr)
{
    setupUI();
}

// Destructeur
MainWindow::~MainWindow()
{
    delete simulation;
}

// Configuration de l'interface utilisateur
void MainWindow::setupUI()
{
    // Style général de l'application
    setStyleSheet(
        "QMainWindow { background-color: #f5f5f5; }"
        "QWidget { font-family: 'Segoe UI', Arial, sans-serif; }");

    // Widget principal
    QWidget *centralWidget = new QWidget(this);
    centralWidget->setStyleSheet("background-color: #f5f5f5;");
    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Carte avec vue personnalisée pour sélection de zone
    scene = new QGraphicsScene(this);
    mapView = new CustomGraphicsView(this);
    mapView->setScene(scene);
    mapView->setStyleSheet(
        "QGraphicsView {"
        "   border: none;"
        "   background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #e8eaf6, stop:1 #c5cae9);"
        "   border-right: 3px solid #3f51b5;"
        "}");
    mapView->setMinimumSize(800, 600);
    // Performance: privilégier des mises à jour minimales pour milliers de véhicules
    mapView->setRenderHint(QPainter::Antialiasing, false);
    mapView->setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
    mapView->setCacheMode(QGraphicsView::CacheBackground);
    mainLayout->addWidget(mapView, 1);

    simulation = new Simulation(15);

    // Panneau de paramètres à droite (vertical)
    QWidget *parametresWidget = new QWidget;
    parametresWidget->setFixedWidth(280);
    parametresWidget->setStyleSheet(
        "QWidget {"
        "   background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2c3e50, stop:1 #34495e);"
        "}");
    QVBoxLayout *parametresLayout = new QVBoxLayout(parametresWidget);
    parametresLayout->setSpacing(12);
    parametresLayout->setContentsMargins(15, 15, 15, 15);

    // Titre du panneau avec style moderne
    QLabel *parametresLabel = new QLabel("PARAMETRES");
    parametresLabel->setAlignment(Qt::AlignCenter);
    parametresLabel->setMinimumHeight(60);
    parametresLabel->setWordWrap(false);
    parametresLabel->setStyleSheet(
        "font-size: 20px;"
        "font-weight: bold;"
        "padding: 18px;"
        "background-color: #3f51b5;"
        "color: white;"
        "border-radius: 8px;"
        "border: 2px solid #5c6bc0;"
        "letter-spacing: 2px;");
    parametresLayout->addWidget(parametresLabel);

    // Séparateur visuel
    QFrame *separator1 = new QFrame;
    separator1->setFrameShape(QFrame::HLine);
    separator1->setStyleSheet("background-color: #546e7a; min-height: 2px; max-height: 2px;");
    parametresLayout->addWidget(separator1);

    // Style des boutons
    QString buttonStyle =
        "QPushButton {"
        "   background-color: #5c6bc0;"
        "   color: white;"
        "   border: none;"
        "   padding: 12px;"
        "   font-size: 13px;"
        "   font-weight: 600;"
        "   border-radius: 6px;"
        "   text-align: left;"
        "   padding-left: 15px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #7986cb;"
        "   transform: translateY(-2px);"
        "}"
        "QPushButton:pressed {"
        "   background-color: #3949ab;"
        "}"
        "QPushButton:disabled {"
        "   background-color: #78909c;"
        "   color: #b0bec5;"
        "}";

    QString actionButtonStyle =
        "QPushButton {"
        "   background-color: #43a047;"
        "   color: white;"
        "   border: none;"
        "   padding: 12px;"
        "   font-size: 13px;"
        "   font-weight: 600;"
        "   border-radius: 6px;"
        "   text-align: left;"
        "   padding-left: 15px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #66bb6a;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #2e7d32;"
        "}";

    QString stopButtonStyle =
        "QPushButton {"
        "   background-color: #e53935;"
        "   color: white;"
        "   border: none;"
        "   padding: 12px;"
        "   font-size: 13px;"
        "   font-weight: 600;"
        "   border-radius: 6px;"
        "   text-align: left;"
        "   padding-left: 15px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #ef5350;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #c62828;"
        "}";

    // Label section Carte
    QLabel *carteLabel = new QLabel("📍 CARTE");
    carteLabel->setStyleSheet("color: #b0bec5; font-weight: bold; font-size: 11px; padding-left: 5px; margin-top: 5px;");
    parametresLayout->addWidget(carteLabel);

    // Boutons Carte
    loadOSMButton = new QPushButton("📂  Charger Carte OSM");
    loadOSMButton->setStyleSheet(buttonStyle);
    loadVehiculesButton = new QPushButton("🚗  Charger Véhicules");
    loadVehiculesButton->setEnabled(false);
    loadVehiculesButton->setStyleSheet(buttonStyle);

    parametresLayout->addWidget(loadOSMButton);
    parametresLayout->addWidget(loadVehiculesButton);

    // Séparateur
    QFrame *separator2 = new QFrame;
    separator2->setFrameShape(QFrame::HLine);
    separator2->setStyleSheet("background-color: #546e7a; min-height: 1px; max-height: 1px; margin: 5px 0;");
    parametresLayout->addWidget(separator2);

    // Label section Zoom
    QLabel *zoomLabel = new QLabel("🔍 ZOOM");
    zoomLabel->setStyleSheet("color: #b0bec5; font-weight: bold; font-size: 11px; padding-left: 5px; margin-top: 5px;");
    parametresLayout->addWidget(zoomLabel);

    zoomInButton = new QPushButton("➕  Zoom Avant");
    zoomInButton->setStyleSheet(buttonStyle);
    zoomOutButton = new QPushButton("➖  Zoom Arrière");
    zoomOutButton->setStyleSheet(buttonStyle);

    parametresLayout->addWidget(zoomInButton);
    parametresLayout->addWidget(zoomOutButton);

    // Séparateur
    QFrame *separator3 = new QFrame;
    separator3->setFrameShape(QFrame::HLine);
    separator3->setStyleSheet("background-color: #546e7a; min-height: 1px; max-height: 1px; margin: 5px 0;");
    parametresLayout->addWidget(separator3);

    // Label section Simulation
    QLabel *simulationLabel = new QLabel("⚡ SIMULATION");
    simulationLabel->setStyleSheet("color: #b0bec5; font-weight: bold; font-size: 11px; padding-left: 5px; margin-top: 5px;");
    parametresLayout->addWidget(simulationLabel);

    speedUpButton = new QPushButton("⏩  Accélérer");
    speedUpButton->setStyleSheet(actionButtonStyle);
    slowButton = new QPushButton("⏪  Ralentir");
    slowButton->setStyleSheet(actionButtonStyle);
    stopButton = new QPushButton("⏹  Stopper");
    stopButton->setStyleSheet(stopButtonStyle);
    resumeButton = new QPushButton("▶  Reprendre");
    resumeButton->setStyleSheet(actionButtonStyle);
    resumeButton->setEnabled(false);

    parametresLayout->addWidget(speedUpButton);
    parametresLayout->addWidget(slowButton);
    parametresLayout->addWidget(stopButton);
    parametresLayout->addWidget(resumeButton);

    parametresLayout->addStretch(); // Espacement flexible en bas

    // Footer avec info
    QLabel *footerLabel = new QLabel(QString::fromUtf8("V2V Simulation 2025"));
    footerLabel->setAlignment(Qt::AlignCenter);
    footerLabel->setStyleSheet(
        "color: #b0bec5; font-size: 10px; padding: 12px; "
        "background-color: rgba(0,0,0,0.3); border-radius: 6px; "
        "font-weight: 500; line-height: 1.5;");
    parametresLayout->addWidget(footerLabel);

    // Ajouter le panneau de paramètres au layout principal
    mainLayout->addWidget(parametresWidget);

    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);

    // Connexions des boutons aux slots
    // connect(loadOSMButton, &QPushButton::clicked, this, &MainWindow::loadOSMData);
    connect(zoomInButton, &QPushButton::clicked, this, &MainWindow::zoomIn);
    connect(zoomOutButton, &QPushButton::clicked, this, &MainWindow::zoomOut);

    connect(speedUpButton, &QPushButton::clicked, this, &MainWindow::accelerer);
    connect(slowButton, &QPushButton::clicked, this, &MainWindow::ralentir);
    connect(loadOSMButton, &QPushButton::clicked, this, &MainWindow::loadOSMData);
    connect(loadVehiculesButton, &QPushButton::clicked, this, &MainWindow::chargerVehicules);
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stopSimulation);
    connect(resumeButton, &QPushButton::clicked, this, &MainWindow::resumeSimulation);
}

void MainWindow::afficherCarte()
{
    scene->clear();
    // Définir correctement la zone de la scène d'après les limites géographiques du graphe
    QRectF bounds = simulation->grapheInstance->obtenirLimitesGeo();
    if (!bounds.isNull())
    {
        // ajouter une petite marge
        qreal margin = std::max(bounds.width(), bounds.height()) * 0.05 + 10.0;
        QRectF marginRect = bounds.adjusted(-margin, -margin, margin, margin);
        // clamper pour éviter des tailles absurdes
        const qreal maxSize = 1e8; // limite arbitraire
        if (marginRect.width() > maxSize || marginRect.height() > maxSize)
        {
            marginRect = QRectF(-maxSize / 2, -maxSize / 2, maxSize, maxSize);
        }
        scene->setSceneRect(marginRect);
        // Nous n'appelons plus fitInView ici — on l'exécutera après avoir ajouté les items
    }
    else
    {
        // fallback raisonnable
        scene->setSceneRect(-1000, -1000, 2000, 2000);
    }

    // Afficher le graphe routier et adapter la vue au contenu réel
    simulation->grapheInstance->afficherGraphe(scene);
    QRectF itemsBBox = scene->itemsBoundingRect();

    qDebug() << "========== DIAGNOSTIC ZONE DE ZOOM (afficherCarte) ==========";
    qDebug() << "Items BoundingBox:" << itemsBBox;
    qDebug() << "  -> Coin haut-gauche:" << QPointF(itemsBBox.left(), itemsBBox.top());
    qDebug() << "  -> Coin bas-droit:" << QPointF(itemsBBox.right(), itemsBBox.bottom());
    qDebug() << "  -> Centre:" << itemsBBox.center();
    qDebug() << "  -> Largeur:" << itemsBBox.width() << "Hauteur:" << itemsBBox.height();
    qDebug() << "Scene Rect:" << scene->sceneRect();
    qDebug() << "MapView size:" << mapView->size();
    qDebug() << "";
    qDebug() << "INSTRUCTIONS: Pour changer la zone de zoom, donnez-moi:";
    qDebug() << "  - Centre souhaité (X, Y) ou";
    qDebug() << "  - Rectangle (X, Y, Largeur, Hauteur)";
    qDebug() << "";

    // ZONE PRÉFÉRÉE DE L'UTILISATEUR (sélectionnée interactivement)
    QRectF zonePreferee(3428.9, 11372.6, 4630.12, 2142.13);

    if (!itemsBBox.isNull() && itemsBBox.isValid())
    {
        qDebug() << "Zone préférée configurée:" << zonePreferee;
        qDebug() << "  -> Centre:" << zonePreferee.center();
        qDebug() << "  -> Dimensions:" << zonePreferee.width() << "x" << zonePreferee.height();

        mapView->fitInView(zonePreferee, Qt::KeepAspectRatio);
        mapView->centerOn(zonePreferee.center());

        qDebug() << "Transform après zoom:" << mapView->transform();
        qDebug() << "✓ FitInView uniquement (pas de zoom supplémentaire)";
    }
    else
    {
        mapView->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
        qDebug() << "ATTENTION: itemsBBox invalide, utilisation de sceneRect";
    }
    qDebug() << "=====================================================";

    // Afficher les véhicules (itérer uniquement sur les véhicules réellement initialisés)
    int nbVehiculesInit = static_cast<int>(simulation->vehicules.size());
    for (int i = 0; i < nbVehiculesInit; ++i)
    {
        if (simulation->vehicules[i])
            simulation->vehicules[i]->afficherDansScene(scene);
    }

    // Mettre à jour les connexions
    simulation->mettreAJourConnexions(scene);

    // Timer pour la logique de déplacement (choisir nouvelle destination)
    QObject::disconnect(timer, nullptr, this, nullptr);
    connect(timer, &QTimer::timeout, this, [this]()
            { simulation->deplacerVehicules(); });
    timer->start(simulation->getVitesseSimulation());

    // Timer pour l'animation fluide (60 FPS)
    if (!animationTimer)
    {
        animationTimer = new QTimer(this);
    }
    QObject::disconnect(animationTimer, nullptr, this, nullptr);
    elapsedTimer.start();
    connect(animationTimer, &QTimer::timeout, this, [this]()
            {
        // Calculer le delta time en secondes
        double deltaTime = elapsedTimer.elapsed() / 1000.0;
        elapsedTimer.restart();
        
        // Mettre à jour les animations
        simulation->updateAnimations(deltaTime);

        // Réafficher les véhicules
        int nbVehiculesLoop = static_cast<int>(simulation->vehicules.size());
        for (int i = 0; i < nbVehiculesLoop; ++i) {
            if (simulation->vehicules[i])
                simulation->vehicules[i]->afficherDansScene(scene);
        }

        // Mettre à jour les connexions
        simulation->mettreAJourConnexions(scene); });
    animationTimer->start(16); // ~60 FPS

    stopButton->setEnabled(true);
    resumeButton->setEnabled(false);
}

void MainWindow::loadOSMData()
{
    // Charger uniquement la carte OSM sans véhicules
    QString filePath = QFileDialog::getOpenFileName(this, "Charger un fichier OSM", "", "Fichiers OSM (*.osm)");
    if (filePath.isEmpty())
    {
        return;
    }

    // Réinitialiser la simulation si elle existe
    if (simulation)
    {
        delete simulation;
        simulation = nullptr;
    }

    // Créer une nouvelle simulation (le nombre de véhicules sera défini plus tard)
    simulation = new Simulation(0);
    simulation->grapheInstance->chargerDepuisOSM(filePath);

    // Afficher seulement la carte (sans véhicules)
    scene->clear();
    QRectF bounds = simulation->grapheInstance->obtenirLimitesGeo();
    if (!bounds.isNull())
    {
        qreal margin = std::max(bounds.width(), bounds.height()) * 0.05 + 10.0;
        QRectF marginRect = bounds.adjusted(-margin, -margin, margin, margin);
        const qreal maxSize = 1e8;
        if (marginRect.width() > maxSize || marginRect.height() > maxSize)
        {
            marginRect = QRectF(-maxSize / 2, -maxSize / 2, maxSize, maxSize);
        }
        scene->setSceneRect(marginRect);
    }
    else
    {
        scene->setSceneRect(-1000, -1000, 2000, 2000);
    }

    // Afficher le graphe routier
    simulation->grapheInstance->afficherGraphe(scene);
    QRectF itemsBBox = scene->itemsBoundingRect();

    qDebug() << "========== DIAGNOSTIC ZONE DE ZOOM (loadOSMData) ==========";
    qDebug() << "Items BoundingBox:" << itemsBBox;
    qDebug() << "  -> Coin haut-gauche:" << QPointF(itemsBBox.left(), itemsBBox.top());
    qDebug() << "  -> Coin bas-droit:" << QPointF(itemsBBox.right(), itemsBBox.bottom());
    qDebug() << "  -> Centre actuel:" << itemsBBox.center();
    qDebug() << "  -> Largeur:" << itemsBBox.width() << "Hauteur:" << itemsBBox.height();
    qDebug() << "Scene Rect:" << scene->sceneRect();
    qDebug() << "MapView size:" << mapView->size();
    qDebug() << "";
    qDebug() << "==> SI LA ZONE NE VOUS PLAÎT PAS, DONNEZ-MOI :";
    qDebug() << "    - Le centre souhaité (X, Y) ou";
    qDebug() << "    - Un rectangle (X, Y, Largeur, Hauteur)";
    qDebug() << "    - Ou 'gauche/droite/haut/bas' pour décaler";
    qDebug() << "";

    // ZONE PRÉFÉRÉE DE L'UTILISATEUR (sélectionnée interactivement)
    QRectF zonePreferee(3428.9, 11372.6, 4630.12, 2142.13);

    if (!itemsBBox.isNull() && itemsBBox.isValid())
    {
        qDebug() << "Zone préférée configurée:" << zonePreferee;
        qDebug() << "  -> Centre:" << zonePreferee.center();
        qDebug() << "  -> Dimensions:" << zonePreferee.width() << "x" << zonePreferee.height();

        mapView->fitInView(zonePreferee, Qt::KeepAspectRatio);
        mapView->centerOn(zonePreferee.center());

        qDebug() << "Transform après zoom:" << mapView->transform();
        qDebug() << "✓ FitInView uniquement (pas de zoom supplémentaire)";
    }
    else
    {
        mapView->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
    }

    // Activer le bouton de chargement des véhicules
    loadVehiculesButton->setEnabled(true);

    QMessageBox::information(this, "Carte chargée", "La carte OSM a été chargée avec succès.\nVous pouvez maintenant charger les véhicules.");
}

void MainWindow::chargerVehicules()
{
    // Vérifier que la carte est chargée
    if (!simulation || !simulation->grapheInstance || simulation->grapheInstance->getListeNoeudsReferences().isEmpty())
    {
        QMessageBox::warning(this, "Erreur", "Veuillez d'abord charger une carte OSM.");
        return;
    }

    // Demander le nombre de véhicules à l'utilisateur
    bool ok;
    int nombreVehicules = QInputDialog::getInt(
        this,
        tr("Nombre de Véhicules"),
        tr("Entrez le nombre de véhicules pour la simulation :"),
        2000, // default
        1,    // min
        5000, // max
        1,
        &ok);

    if (!ok)
    {
        return;
    }

    // Mettre à jour le nombre de véhicules dans la simulation
    simulation->nombreVehicules = nombreVehicules;

    // Initialiser les véhicules
    simulation->initialiserVehicules();

    // Réafficher la carte avec les véhicules
    afficherCarte();

    QMessageBox::information(this, "Véhicules chargés",
                             QString("Les %1 véhicules ont été chargés et positionnés sur la carte.").arg(nombreVehicules));
}

// Zoom avant
void MainWindow::zoomIn()
{
    mapView->scale(1.2, 1.2);
}

// Zoom arrière
void MainWindow::zoomOut()
{
    mapView->scale(0.8, 0.8);
}

void MainWindow::accelerer()
{
    simulation->accelerer();
    timer->setInterval(simulation->getVitesseSimulation());
}

void MainWindow::ralentir()
{
    simulation->ralentir();
    timer->setInterval(simulation->getVitesseSimulation());
}

void MainWindow::stopSimulation()
{
    timer->stop();
    if (animationTimer)
    {
        animationTimer->stop();
    }
    stopButton->setEnabled(false);
    resumeButton->setEnabled(true);
}

void MainWindow::resumeSimulation()
{
    timer->start(simulation->getVitesseSimulation());
    if (animationTimer)
    {
        elapsedTimer.restart();
        animationTimer->start(16);
    }
    stopButton->setEnabled(true);
    resumeButton->setEnabled(false);
}

// Gestion du zoom avec la molette de la souris
void MainWindow::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() > 0)
    {
        zoomIn();
    }
    else
    {
        zoomOut();
    }
}

// Gestion des événements du clavier pour zoomer avec les touches
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Plus)
    {
        zoomIn(); // Zoom avant  '+'
    }
    else if (event->key() == Qt::Key_Minus)
    {
        zoomOut(); // Zoom arrière '-'
    }
}
