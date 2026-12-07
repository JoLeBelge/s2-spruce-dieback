#ifndef ARDONE_DATE_H
#define ARDONE_DATE_H

#include <vector>
#include <map>
#include <memory>
#include <string>
#include "../third-party/date/include/date/date.h"
#include <boost/spirit/include/classic_file_iterator.hpp>
#include <boost/filesystem.hpp>
#include <boost/spirit/include/qi.hpp>
#include "../source/rasterfile.h"
#include "../../force/src/modules/cross-level/date-cl.h"
#include "../../force/src/modules/cross-level/quality-cl.h"

namespace qi = boost::spirit::qi;
using namespace date;

class rasterFiles;
class pts;

year_month_day ymdFromString(std::string date);
std::vector<pts> readPtsFile(std::string aFilePath);
std::vector<std::vector<std::string>> parseCSV2V(std::string aFileIn, char aDelim);
double getCRtheorique(year_month_day ymd);
//std::string getNameMasqueEP();

class ardOneDate
{
public:
    ardOneDate(date_t adate,std::string rasterName,std::string outputDir);
    std::string fname, outDir;
    year_month_day  mDate;
    year_month_day  * mPtrDate;
    date_t mDate2;
    double mXmin, mYmin, mXmax, mYmax;
    int mXSize,mYSize;

    std::string getDate();

    double getCRth() { return getCRtheorique(mDate); }
    double getCRnormVal(int aCol);

    bool operator < (const ardOneDate& t) const;
    year_month_day getymd() const { return mDate; }
    year_month_day * const & getymdPt() const{ return mPtrDate; }
    int gety() const { return mDate.year().y_; }
    void computeNormaliseCR();
    void readCRnormLine(int aRow);
    void computeCodeLine();
    int getCodeLine(int aCol) const;
    bool openDS();
    void closeDS();
    void masqueSpecifique();
    void readMasqLine(int aRow);
    //int getMasqVal(int aCol);

    std::string getRasterCRnormName(){return outDir+"/"+getDate()+"_CRswirNorm.tif";}
    //std::string getRasterCRName(){return outDir+"/"+getDate()+"_CRswir.tif";}
    std::string getRasterMasqSecName(){return outDir+"/"+getDate()+"_masq_sol_nu.tif";}


    float * scanLineCR;
    int * scanLineCode;
    float * scanLineSolNu;
    GDALDataset  * mDScrnom;
    GDALDataset  * mDSsolnu;

protected:
    float * scanPix;
};

#endif // ARDONE_DATE_H
