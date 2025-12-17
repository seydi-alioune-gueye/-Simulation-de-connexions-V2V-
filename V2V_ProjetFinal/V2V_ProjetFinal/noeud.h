#ifndef NOEUD_H_INCLUDED
#define NOEUD_H_INCLUDED
#include <QVector>
#include <QPointF>
class noeud
{
private:
    long long id;
    double latitude;
    double longitude;
    QVector<noeud *> noeudsVoisins;
    // Transformation globale scène
    static double s_originX;
    static double s_originY;
    static double s_scale;

public:
    noeud(long long id, double lat, double lon);
    noeud();
    // Conversion géographique -> scène
    QPointF geoToScene() const;
    // Getters
    long long getId() const;
    double getLatitude() const;
    double getLongitude() const;
    // Voisins
    QVector<noeud *> getNoeudsVoisins() const;
    void ajouterVoisin(noeud *voisin);
    // Projection Lambert 93
    double X_lambert93() const;
    double Y_lambert93() const;
    // Configuration globale de la scène
    static void setSceneTransform(double originX, double originY, double scale);
    static void getSceneTransform(double &originX, double &originY, double &scale);
};
#endif // NOEUD_H_INCLUDED
