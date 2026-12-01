#ifndef DCS_H
#define DCS_H
#include "../../force/src/modules/higher-level/param-hl.h"
#include "../../force/src/modules/cross-level/tile-cl.h"
#include "../../force/src/modules/higher-level/read-ard-hl.h"
#include <iostream>
#include <fstream>
#include "vector"

#include "cmath"
#include "../source/tuiles2OneDate.h"
#include "../source/tuiles2onedatesco.h"
#include "../source/ts1pos.h"
#include <filesystem>
//#include "date.h"

int list_ard(int tx, int ty, sen_t *sen, par_hl_t *phl, dir_t *dir);
extern std::string d1,d2;
using namespace date;

class dc;

class dcs
{
public:
    dcs(par_hl_t * param);
    par_hl_t * phl;
    std::vector<dc> alldc;
    void detectScolyte();
};

class dc
{
public:
    int tileX, tileY;
    std::string dirName, dirHighLev, name;
    double tulx, tuly; // tile upper left,  projected
    bool L2ARDexist();
    void getTransform(double * tr);
    std::string getName(){return name;}
    std::string getHL(){return dirHighLev;}
    dc(par_hl_t * param, int& x, int& y);
    par_hl_t *phl;

    void detectScolyte();
    void analyseTS();
    bool openDS();
    void closeDS();
    void writeRes1pos(TS1Pos * ts) const;
    std::string getNameES(int y){
        return dirHighLev+"/etatSanitaire_"+std::to_string(y)+".tif";
    }
    std::string getNameMasque(){
        return dirHighLev+"/mask.tif";
    }
    // produit; tout les produits ARD
    std::vector<tuileS2OneDateSco *>  mVProdutsOK;
    // vector des années couvertes par la TS
    std::vector<int> mYs;
    // masque pessière R1 -> sert de template pour la création des raster résultats.
    GDALDataset  * mDSmaskR1;
    std::map<int,GDALDataset *> mMapResults;
    std::map<int,float *> mSL;
    int mX,mY;
    float * scanLineR1;
    float * scanLineR2;
    float * scanPix;
};


#endif // DCS_H
