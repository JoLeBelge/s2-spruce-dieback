#include "ardOneDate.h"


std::string path_otb("/home/jo/app/OTB-10.0.0/bin/");
std::string compr_otb="?&gdal:co:INTERLEAVE=BAND&gdal:co:TILED=YES&gdal:co:BIGTIFF=YES&gdal:co:COMPRESS=DEFLATE&gdal:co:ZLEVEL=9";

bool overw(0);
int year_analyse(6666);
double Ydebug(0);
double seuilCR(1.7);
extern bool mDebug;

double w1= 865;
double w_ = 1610;
double w2 = 2190;
double a1(0.58880089);
double b1(0.05537490);
double b2 (-0.10809739);
double b3 (-0.01737327);
double b4 (-0.02677137);
double cst(2.0*M_PI/365.25);

double getCRtheorique(year_month_day ymd){
    year_month_day startOfYear(year{ymd.year()},month{1},day{1});
    days daysSinceStartOfYear = date::sys_days(ymd) - date::sys_days(startOfYear);
    int x=daysSinceStartOfYear.count()+1;
    return a1 + b1*sin(cst*x)+ b2*cos(cst*x)+ b3*sin(cst*2*x)+ b4*cos(cst*2*x);
}


ardOneDate::ardOneDate(date_t adate,std::string rasterName,std::string outputDir):fname(rasterName),outDir(outputDir),mDScrnom(NULL),mDSsolnu(NULL),scanPix(NULL),scanLineSolNu(NULL),scanLineCode(NULL),scanLineCR(NULL){
    year_month_day ymd(year{adate.year},month{adate.month},day{adate.day});
    mDate=ymd;
    mPtrDate=&mDate;
    mDate2=adate;

    GDALDataset * mDS= (GDALDataset *) GDALOpen( fname.c_str(), GA_ReadOnly );
    mXSize=mDS->GetRasterXSize();
    mYSize=mDS->GetRasterYSize();

    boost::filesystem::path dir(outDir);
    if(!boost::filesystem::exists(dir)){boost::filesystem::create_directory(dir);}
}

void ardOneDate::computeNormaliseCR(){
    if ((!boost::filesystem::exists(getRasterCRnormName()) | overw) ){
        // CRSWIR = SWIR1 / ( NIRa + (lSWIR1-lNIRa)* ((SWIR2 - NIRa) / (lSWIR2-lNIRa)  )   )
        double cr = getCRth();
        // gain de 1/50, comme cela je stoque des valeurs de 0 à 5 sur du 8 bits

        //std::string exp("im2b1/(im1b1+(1610-865)* ((im3b1-im1b1)/(2190-865)))");
        //std::string exp("127*im1b9/(im1b8+(1610-865)* ((im1b10-im1b8)/(2190-865)))");
        //std::string exp("50*im1b9/("+std::to_string(cr)+"*(im1b8+(1610-865)* ((im1b10-im1b8)/(2190-865))))");
        // ContRemSwir définition de force, pas le même indice que fordead, a l'air plus discriminant
         /*tmp = (ard[t].dat[b1][p] * (w2 - w_) + 
                 ard[t].dat[b2][p] * (w_ - w1)) / 
                (w2 - w1);
          ts->tss_[t][p] = (short)(ard[t].dat[b_][p] - tmp);
          */
        std::string exp("(50.0/"+std::to_string(cr)+")*(im1b9-(im1b8*"+std::to_string(w2-w_)+"+ im1b10*"+std::to_string(w_-w1)+")/"+std::to_string(w2-w1)+")");
        std::string aCommand(path_otb+"otbcli_BandMathX -il "+fname+" -out '"+ getRasterCRnormName() + compr_otb+"' int16 -exp '"+exp+"' -ram 5000 -progress 0");
        std::cout << aCommand << std::endl;
        system(aCommand.c_str());
    }
}

void ardOneDate::masqueSpecifique(){
    if (mDebug){std::cout << "detection sol nu .." ;}
    /* voir slide de Raphael D.
    1) détection sol nu
    swir1>12.5% et r+v >8% ça aurait pu être OU mais alors ça marche pas bien. attention, R+V>8 pct c'est plutot 16 pct car on additionne la réflectance
    2) nuage
    NG= G/(NIRa+Red+Green) > 0.15
    B>4%
    ainsi que tout les pixels à moins de 30 m (3 pixes donc)
    */
    std::string aQAIfile =fname;
    boost::replace_all(aQAIfile, "BOA", "QAI");
    std::string aMaskCloud=outDir+"/"+getDate()+"_masq_cloud.tif";
    GDALDataset * aDS= (GDALDataset *) GDALOpen( aQAIfile.c_str(), GA_ReadOnly );
    if(aDS!=NULL){
        int16_t *scanB = (int16_t *) CPLMalloc( sizeof( int16_t ) * mXSize * mYSize );
        int16_t *scanBres = (int16_t *) CPLMalloc( sizeof( int16_t ) * mXSize * mYSize );
        aDS->GetRasterBand(1)->RasterIO( GF_Read, 0, 0, mXSize, mYSize, scanB, mXSize,mYSize, GDT_Int16, 0, 0 );
        int res=0;
        for (int p = 0; p < mXSize*mYSize; p++)
        {
            res=get_cloud_from_value(scanB[p]);
            scanBres[p]  = res;
        }
        const char *pszFormat = "GTiff";
        char **papszOptions = nullptr;
        papszOptions = CSLSetNameValue(papszOptions, "COMPRESS", "DEFLATE");
        GDALDriver *poDriver;
        poDriver = GetGDALDriverManager()->GetDriverByName(pszFormat);
        GDALDataset * poDstDS= poDriver->Create(aMaskCloud.c_str(), mXSize,mYSize, 1, GDT_Int8 , papszOptions);
        poDstDS->SetProjection( aDS->GetProjectionRef() );
        double transform[6];
        aDS->GetGeoTransform(transform);
        poDstDS->SetGeoTransform( transform );
        poDstDS->GetRasterBand(1)->RasterIO( GF_Write, 0, 0, mXSize, mYSize, scanBres, mXSize,mYSize,GDT_Int16, 0, 0 );
        GDALClose(aDS);
        GDALClose(poDstDS);
        CPLFree(scanB);
        CPLFree(scanBres);
    }
    std::string out=getRasterMasqSecName();
    if (!boost::filesystem::exists(out) | overw) {
        //im 1 = masque cloud
        //im 2 = swir1
        //im 3 = r
        //im 4 = v
        // valeur 1 : ok - 2 : sol nu détection swir - 3 sol nul détection r+v
        //std::string exp("im2b1>0 ? 0 : im1b9>1250 and im1b1 < 600 and (im1b2+im1b3)>800 ? 2 : 1");
        std::string exp("im2b1>0 ? 0 : 1");
        std::string aCommand(path_otb+"otbcli_BandMathX -il "+fname+ " "+ aMaskCloud+" -out '"+ out + compr_otb+"' uint8 -exp '"+exp+"' -ram 5000 -progress 0");
        std::cout << aCommand << std::endl;
        system(aCommand.c_str());
    }
}

void ardOneDate::readCRnormLine(int aRow){
    if( mDScrnom != NULL && mDScrnom->GetRasterBand(1)->GetYSize() > aRow && aRow >=0){
        mDScrnom->GetRasterBand(1)->RasterIO( GF_Read, 0, aRow, mXSize, 1, scanLineCR, mXSize,1, GDT_Float32, 0, 0 );
    } else {
        std::cout << "readCRnormLine ; failed for " << getRasterCRnormName() <<  std::endl;
    }
}

bool ardOneDate::openDS(){

    bool aRes(0);
    if (exists(getRasterCRnormName()) && exists(getRasterMasqSecName())){
        mDScrnom= (GDALDataset *) GDALOpen( getRasterCRnormName().c_str(), GA_ReadOnly );
        mDSsolnu= (GDALDataset *) GDALOpen( getRasterMasqSecName().c_str(), GA_ReadOnly );

        if( mDSsolnu == NULL |  mDScrnom == NULL)
        {
            std::cout << "dataset pas ouvert correctement pour tuile " << fname << std::endl;
            closeDS();
        } else {
            aRes=1;
            scanPix=(float *) CPLMalloc( sizeof( float ) * 1 );
            scanLineSolNu=(float *) CPLMalloc( sizeof( float ) * mYSize );
            scanLineCR=(float *) CPLMalloc( sizeof( float ) * mYSize );
            scanLineCode=(int *) CPLMalloc( sizeof( int ) * mYSize );
        }
    } else {
        std::cout << "ne trouve pas " << getRasterCRnormName() << " \n" << " ou bien " << getRasterMasqSecName() << std::endl;
    }
    return aRes;
}
void ardOneDate::closeDS(){
    if (mDScrnom != NULL){GDALClose( mDScrnom );}
    if (mDSsolnu != NULL){GDALClose( mDSsolnu );}
    if (scanPix!=NULL){ CPLFree(scanPix);}
    if (scanLineSolNu!=NULL){ CPLFree(scanLineSolNu);}
    if (scanLineCR!=NULL){ CPLFree(scanLineCR);}
    if (scanLineCode!=NULL){ CPLFree(scanLineCode);}
}

void ardOneDate::readMasqLine(int aRow){
    if( mDSsolnu != NULL && mDSsolnu->GetRasterBand(1)->GetYSize() > aRow && aRow >=0){
        mDSsolnu->GetRasterBand(1)->RasterIO( GF_Read, 0, aRow, mXSize, 1, scanLineSolNu, mXSize,1, GDT_Float32, 0, 0 );
    }else {
        std::cout << "readMasqLine ; failed for " << getRasterMasqSecName() <<  std::endl;
    }
}

/*double ardOneDate::getCRnormVal(int aCol){
    // applique le gain
    return scanLineCR[aCol]*1.0/127.0;
}*/

void ardOneDate::computeCodeLine(){
    for (int col(0); col< mYSize ; col++){
        int solnu = scanLineSolNu[col];
        if (solnu==0){scanLineCode[col]=0;
        }else if(solnu==2 | solnu==3){
            scanLineCode[col]=3;
            // ci-dessous donc pour solnu=1 (zone oK)
        } else {
            double crnorm=scanLineCR[col]*1.0/50.0;
            if (crnorm<=seuilCR) {
                scanLineCode[col]=1;
            } else  {
                scanLineCode[col]=2;
            }
        }
    }
}

std::string ardOneDate::getDate(){return format("%Y%m%d", mDate);}
