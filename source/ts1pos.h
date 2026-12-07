#ifndef TS1POS_H
#define TS1POS_H
#include "../third-party/date/include/date/date.h"
#include <iostream>
#include "map"
#include "ardOneDate.h"
#include "algorithm"
using namespace date;

extern bool mDebug;

bool isScolyte(int x);

class ardOneDate;
class pts;

class TS1Pos;
class TS1PosTest;

class TS1Pos{
    public:
    TS1Pos(int aU, int aV, std::vector<int> * aVYears, int n, std::vector<ardOneDate*> aVTuiles):mU(aU),mV(aV),mVDates(n,NULL),mVEtat(n,0),mVEtatFin(n,0),c(0),mVPtrTS2(aVTuiles){
        for (int y : * aVYears){
            mVRes.emplace(std::make_pair(y,0));
        }
    }
    void add1Date(year_month_day * ymd,int code){
        mVDates.at(c)=ymd;
        mVEtat.at(c)=code;
        c++;
    }
    void writeIntermediateRes1pos();
    // effectue l'analyse ; détection de plusieurs dates consécutives avec état dépérissant ou sol nu
    void analyse();
    // enlève les code 0
    void nettoyer();
    void restrictRetourNorm();
    void detectMelange();
    void detectStresseEtRetour();
    //simplification des vecteurs pour supprimer les dates consécutives qui ont le même état et ne garder que la date moyenne
    void concateneEtat(std::vector<year_month_day> *aVD, std::vector<int>*  aVE, std::vector<std::vector<int> > *aVPosInit, std::vector<int> *aVDuree=NULL);
    bool repetition(int pos, int val);
    bool repetition(int pos, int val, std::vector<int> *aVPt);
    int filtreVoisinDirect(int i, int val);
    int getEtatPourAnnee(int y);
    void printDetail();
    int getPositionFirstSco();
    int getDelaisCoupe(int y,bool firstDate=0);
    int mU, mV;

    std::map<int,int> mVRes;
    protected:
    std::vector<year_month_day *> mVDates;
    std::vector<int> mVEtat;
    std::vector<int> mVEtatFin;
    std::vector<ardOneDate*> mVPtrTS2;
    int c;
};

#endif // TS1POS_H
