#include "graphe.h"
#include <QFile>
#include <QXmlStreamReader>
#include <QDebug>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QRandomGenerator>
#include <algorithm>

graphe::graphe() {}

QMap<long long, noeud *> graphe::getListeNoeudsReferences() const
{
    return listeNoeudsReferences;
}

void graphe::ajouteNoeud(noeud *node)
{
    if (node)
    {
        listeNoeuds[node->getId()] = node;
    }
}

void graphe::ajouteArete(arete *edge)
{
    if (edge)
    {
        listeAretes.append(edge);
    }
}

void graphe::afficherGraphe(QGraphicsScene *scene) const
{
    if (!scene)
    {
        qWarning() << "Scene invalide passée à afficherGraphe()";
        return;
    }

    if (listeNoeuds.isEmpty() || listeAretes.isEmpty())
    {
        qWarning() << "Le graphe est vide ou incomplet.";
        return;
    }

    const int ITEM_THRESHOLD = 10000;      // seuil pour optimisation du rendu
    const int NODE_DISPLAY_MAX = 200000;   // seuil max pour afficher les nœuds (avec sampling)
    const int TARGET_NODE_DISPLAY = 15000; // cible : afficher environ 15k nœuds max

    QColor marron(150, 75, 0);

    // Si beaucoup d'arêtes, créer un path global pour les arêtes (réduction d'objets)
    if (listeAretes.size() > ITEM_THRESHOLD)
    {
        QPainterPath fullPath;
        for (const auto &edge : listeAretes)
        {
            noeud *debut = edge->getDebut();
            noeud *fin = edge->getFin();
            if (!debut || !fin)
                continue;
            QPointF d = debut->geoToScene();
            QPointF f = fin->geoToScene();
            fullPath.moveTo(d);
            fullPath.lineTo(f);
        }
        QGraphicsPathItem *pathItem = scene->addPath(fullPath, QPen(Qt::blue, 0.5));
        pathItem->setZValue(0);
    }
    else
    {
        for (const auto &edge : listeAretes)
        {
            noeud *debut = edge->getDebut();
            noeud *fin = edge->getFin();
            if (!debut || !fin)
                continue;

            QPointF debutScene = debut->geoToScene();
            QPointF finScene = fin->geoToScene();

            bool debutEstReference = listeNoeudsReferences.contains(debut->getId());
            bool finEstReference = listeNoeudsReferences.contains(fin->getId());

            QColor couleurArrete = (debutEstReference && finEstReference) ? marron : Qt::blue;
            scene->addLine(QLineF(debutScene, finScene), QPen(couleurArrete, 0.5))->setZValue(0);
        }
    }

    // Dessiner les nœuds avec sampling adaptatif
    if (listeNoeudsReferences.size() <= NODE_DISPLAY_MAX)
    {
        // Déterminer une taille de point visible en unités de scène
        qreal sceneMaxDim = std::max(scene->sceneRect().width(), scene->sceneRect().height());
        if (sceneMaxDim <= 0)
            sceneMaxDim = 1000.0;

        // Taille plus petite pour grandes cartes : entre 0.5 et 3 unités de scène
        qreal nodeSize = std::clamp(sceneMaxDim / 5000.0, 0.5, 3.0);
        qreal half = nodeSize / 2.0;

        // Calculer le taux de sampling pour afficher TARGET_NODE_DISPLAY nœuds
        int sampleRate = std::max(1, static_cast<int>(listeNoeudsReferences.size() / TARGET_NODE_DISPLAY));

        if (sampleRate > 1)
        {
            qDebug() << "Carte avec" << listeNoeudsReferences.size() << "nœuds → Affichage avec sampling : 1 nœud sur" << sampleRate
                     << "(" << listeNoeudsReferences.size() / sampleRate << "nœuds visibles)";
        }
        else
        {
            qDebug() << "Affichage de tous les" << listeNoeudsReferences.size() << "nœuds";
        }

        int counter = 0;
        for (const auto &node : listeNoeudsReferences)
        {
            if (counter++ % sampleRate == 0)
            {
                QPointF nodeScene = node->geoToScene();
                scene->addEllipse(nodeScene.x() - half, nodeScene.y() - half, nodeSize, nodeSize,
                                  QPen(Qt::NoPen), QBrush(Qt::red))
                    ->setZValue(1);
            }
        }
    }
    else
    {
        qDebug() << "Trop de nœuds référencés (" << listeNoeudsReferences.size()
                 << "). Affichage des nœuds désactivé pour optimiser les performances.";
    }

    Q_UNUSED(listeNoeuds);
    Q_UNUSED(listeAretes);
}

// charger le fichier osm
void graphe::chargerDepuisOSM(const QString &fichierOSM)
{
    QFile file(fichierOSM);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Impossible d'ouvrir le fichier OSM:" << fichierOSM;
        return;
    }

    QXmlStreamReader xml(&file);

    QMap<long long, noeud *> noeudsTemp; // Pour associer les IDs aux nœuds
    QStringList typesRoutesPracticables = {"residential", "primary", "secondary", "tertiary", "service"};

    while (!xml.atEnd() && !xml.hasError())
    {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement)
        {
            if (xml.name() == QStringLiteral("node"))
            {
                long long id = xml.attributes().value("id").toLongLong();
                double lat = xml.attributes().value("lat").toDouble();
                double lon = xml.attributes().value("lon").toDouble();

                // Vérification minimale des coordonnées
                if (qIsFinite(lat) && qIsFinite(lon))
                {
                    noeud *newNode = new noeud(id, lat, lon);
                    listeNoeuds[id] = newNode;
                    noeudsTemp[id] = newNode;
                }
                else
                {
                    qWarning() << "Coordonnées invalides pour node id=" << id;
                }
            }
            else if (xml.name() == QStringLiteral("way"))
            {
                QVector<long long> noeudsDeLArrete;
                QString type;

                // Lecture des nœuds et tags jusqu'à la fin du "way"
                while (!xml.atEnd())
                {
                    QXmlStreamReader::TokenType innerToken = xml.readNext();

                    if (innerToken == QXmlStreamReader::StartElement)
                    {
                        if (xml.name() == QStringLiteral("nd"))
                        {
                            long long ref = xml.attributes().value("ref").toLongLong();
                            if (ref != 0)
                                noeudsDeLArrete.append(ref);
                        }
                        else if (xml.name() == QStringLiteral("tag"))
                        {
                            if (xml.attributes().value("k") == QStringLiteral("highway"))
                            {
                                type = xml.attributes().value("v").toString();
                            }
                        }
                    }
                    else if (innerToken == QXmlStreamReader::EndElement && xml.name() == QStringLiteral("way"))
                    {
                        break;
                    }
                }

                // Si la route est dans la liste, enregistrer les nœuds référencés ET créer les arêtes
                if (typesRoutesPracticables.contains(type))
                {
                    for (long long id : noeudsDeLArrete)
                    {
                        noeud *refNode = noeudsTemp.value(id, nullptr);
                        if (refNode)
                        {
                            listeNoeudsReferences[id] = refNode;
                        }
                    }

                    // Créer les arêtes (segment par segment) UNIQUEMENT pour les routes praticables
                    for (int i = 0; i + 1 < noeudsDeLArrete.size(); ++i)
                    {
                        long long idDebut = noeudsDeLArrete[i];
                        long long idFin = noeudsDeLArrete[i + 1];

                        noeud *debut = noeudsTemp.value(idDebut, nullptr);
                        noeud *fin = noeudsTemp.value(idFin, nullptr);

                        if (debut && fin)
                        {
                            debut->ajouterVoisin(fin);
                            fin->ajouterVoisin(debut);

                            arete *newEdge = new arete(debut, fin);
                            newEdge->setType(type);
                            newEdge->setPoids(newEdge->getDistanceLambert93());
                            listeAretes.append(newEdge);
                        }
                    }
                }
            }
        }
    }

    if (xml.hasError())
    {
        qWarning() << "Erreur lors de la lecture du fichier OSM:" << xml.errorString();
    }

    file.close();

    qDebug() << "Nombre de nœuds chargés :" << listeNoeuds.size();
    qDebug() << "Nombre d'arêtes chargées :" << listeAretes.size();
    qDebug() << "Nombre de nœuds référencés dans les routes :" << listeNoeudsReferences.size();
}

noeud *graphe::getNoeudAleatoire() const
{
    if (listeNoeudsReferences.isEmpty())
    {
        return nullptr;
    }

    QList<long long> ids = listeNoeudsReferences.keys();
    int indexAleatoire = QRandomGenerator::global()->bounded(ids.size());
    long long idAleatoire = ids[indexAleatoire];
    noeud *node = listeNoeudsReferences.value(idAleatoire, nullptr);

    return node;
}

QRectF graphe::obtenirLimitesGeo() const
{
    if (listeNoeuds.isEmpty())
        return QRectF();

    // Calculer min/max en Lambert93 (utiliser directement les fonctions X_lambert93/Y_lambert93)
    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();

    for (const auto &n : listeNoeuds)
    {
        double x = n->X_lambert93();
        double y = n->Y_lambert93();
        if (!std::isfinite(x) || !std::isfinite(y))
            continue;
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
    }

    if (minX == std::numeric_limits<double>::infinity())
        return QRectF();
    double width = maxX - minX;
    double height = maxY - minY;

    // Définit une taille maximale pratique pour la scène (en "unités de scène")
    const double MAX_SCENE_SIZE = 20000.0; // ajustable selon perf / qualité
    double scale = 1.0;
    if (width > 0 && height > 0)
    {
        double maxDim = std::max(width, height);
        scale = std::min(1.0, MAX_SCENE_SIZE / maxDim);
    }

    // Initialiser la transformation globale utilisée par noeud::geoToScene()
    noeud::setSceneTransform(minX, minY, scale);

    // La scène couvrira [0, 0] .. [width*scale, height*scale]
    QRectF rect(0.0, 0.0, width * scale, height * scale);
    return rect;
}
