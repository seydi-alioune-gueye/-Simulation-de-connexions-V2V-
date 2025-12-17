#ifndef SOMMET_H
#define SOMMET_H

class Sommet
{

private:
    int id;
    int x, y;

public:
    Sommet(int identifiant, int x, int y);
    Sommet(int identifiant);
    int getId() const;
    int getX() const;
    void setX(int x);
    int getY() const;
    void setY(int x);
};

// sommet.h — removed. This header previously defined Sommet which is not used anymore.

#ifndef SOMMET_H
#define SOMMET_H

// Placeholder header kept to avoid accidental includes. The Sommet type is no longer used.

#endif // SOMMET_H
