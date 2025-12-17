#include "noeud.h"
#include <cmath>

// Variables statiques
double noeud::s_originX = 0.0;
double noeud::s_originY = 0.0;
double noeud::s_scale   = 1.0;

noeud::noeud(long long id, double lat, double lon)
    : id(id), latitude(lat), longitude(lon)
{
}

noeud::noeud()
    : id(0), latitude(0.0), longitude(0.0)
{
}

long long noeud::getId() const { return id; }
double noeud::getLatitude() const { return latitude; }
double noeud::getLongitude() const { return longitude; }

QVector<noeud*> noeud::getNoeudsVoisins() const {
    return noeudsVoisins;
}

void noeud::ajouterVoisin(noeud* voisin) {
    if (!noeudsVoisins.contains(voisin))
        noeudsVoisins.append(voisin);
}

// ----- PROJECTION LAMBERT93 -----

double noeud::X_lambert93() const {
    const double e = 0.0818191910428158;
    const double lambda0 = 3.0 * M_PI / 180.0;
    const double n = 0.7256077650;
    const double c = 11754255.426;
    const double X0 = 700000.0;

    double phi = latitude * M_PI / 180.0;
    double lambda = longitude * M_PI / 180.0;

    double L = log( tan(M_PI/4 + phi/2) *
                   pow((1 - e*sin(phi)) / (1 + e*sin(phi)), e/2) );

    double R = c * exp(-n * L);
    double gamma = n * (lambda - lambda0);

    return X0 + R * sin(gamma);
}

double noeud::Y_lambert93() const {
    const double e = 0.0818191910428158;
    const double lambda0 = 3.0 * M_PI / 180.0;
    const double n = 0.7256077650;
    const double c = 11754255.426;
    const double Y0 = 6600000.0;

    double phi = latitude * M_PI / 180.0;
    double lambda = longitude * M_PI / 180.0;

    double L = log( tan(M_PI/4 + phi/2) *
                   pow((1 - e*sin(phi)) / (1 + e*sin(phi)), e/2) );

    double R = c * exp(-n * L);
    double gamma = n * (lambda - lambda0);

    return Y0 - R * cos(gamma);
}

// ----- CONVERSION VERS SCÈNE -----

QPointF noeud::geoToScene() const {
    double x = X_lambert93();
    double y = Y_lambert93();

    double sx = (x - s_originX) * s_scale;
    double sy = (y - s_originY) * s_scale;

    return QPointF(sx, sy);
}

// ----- CONFIGURATION GLOBALE -----

void noeud::setSceneTransform(double originX, double originY, double scale) {
    s_originX = originX;
    s_originY = originY;
    s_scale   = scale;
}

void noeud::getSceneTransform(double &originX, double &originY, double &scale) {
    originX = s_originX;
    originY = s_originY;
    scale   = s_scale;
}
