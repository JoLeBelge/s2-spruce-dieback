#include "dc_barkbeetle.h"

extern "C" {
int list_ard(int tx, int ty, sen_t *sen, par_hl_t *phl, dir_t *dir);
}
bool mDebug(0);
extern bool mPrintDetail;

dcs::dcs(par_hl_t *param):phl(param)
{
    int *allow_x = NULL, *allow_y = NULL, allow_k;

    // read tile allow-list
    if (boost::filesystem::exists(phl->f_tile)){

        if (tile_readlist(phl->f_tile, &allow_x, &allow_y, &allow_k) != SUCCESS){
            printf("Reading tile file failed!");
        } else  {


            for (int i(0); i<allow_k;i++){

                if (phl->tx[0] < allow_x[i]+1 & phl->tx[1] > allow_x[i]-1 & phl->ty[0] < allow_y[i]+1 & phl->ty[1] > allow_y[i]-1){
                    std::cout << "allow_x " << allow_x[i] << ", allow_y " << allow_y[i]<< std::endl;

                    dc datacube(phl, allow_x[i],allow_y[i]);
                    if (datacube.L2ARDexist()){
                        alldc.push_back(datacube);
                    } else {
                        std::cout << "datacube " << datacube.dirName << "n'existe pas!" << std::endl;
                    }
                }
            }
            std::cout << "Inititalisation des datacubes ; " << alldc.size() << " tuiles" << std::endl;

        }
    } else {
        std::cout << " tile X range :"  <<phl->tx[0] << " to "<<phl->tx[1] << std::endl;
        std::cout << " tile Y range :"  <<phl->ty[0] << " to "<<phl->ty[1] << std::endl;
        for (int x=phl->tx[0]; x < phl->tx[1];x++){
            for (int y=phl->ty[0]; y < phl->ty[1];y++){
                dc datacube(phl, x,y);
                if (datacube.L2ARDexist()){
                    alldc.push_back(datacube);
                }
            }
        }
    }

}

void dcs::detectScolyte(){
    std::cout <<" dectect scolyte " << std::endl;
    for (dc datacube : alldc){
        std::cout <<"one dc " << std::endl;
        datacube.detectScolyte();
    }
}

std::string dc::getNameMasque(){
    char aname[NPOW_10];
    snprintf(aname, NPOW_10, "%s/X%04d_Y%04d/%s", phl->d_mask, tileX, tileY,phl->b_mask);
    return aname;
}

dc::dc(par_hl_t *param, int &x, int &y):phl(param), tileX(x), tileY(y)
{
    char fname[NPOW_10];
    char tilename[NPOW_10];
    snprintf(fname, NPOW_10, "%s/X%04d_Y%04d", phl->d_lower, tileX, tileY);
    snprintf(tilename, NPOW_10, "X%04d_Y%04d", tileX, tileY);

    name=tilename;
    dirName=fname;
    snprintf(fname, NPOW_10, "%s/X%04d_Y%04d", phl->d_higher, tileX, tileY);
    dirHighLev=fname;

    OGRSpatialReference source, target;
    source.importFromEPSG(4326);
    target.importFromEPSG(3812);

    OGRPoint origin(51.0,2.5);
    origin.assignSpatialReference(&source);
    origin.transformTo(&target);
    int tile_size=5000;
    tulx= origin.getX() + tile_size*x;
    tuly= origin.getY() - tile_size*y;

    for (int t=phl->date_range[0].year;t<phl->date_range[1].year+1;t++){
        mYs.push_back(t);
    }

    //list_ard pour avoir un listing des ARD level2?
    dir_t dir;
    char bname[NPOW_10];
    // get ARD file listing, skip if tile is empty
    date_t adate;
    if (list_ard(tileX, tileY, &phl->sen, phl, &dir) != FAILURE){
        for (int t=0; t<dir.n; t++){
            // read main product
            copy_string(bname, 1024, dir.list[t]);
            concat_string_2(fname, NPOW_10, dir.name, bname, "/");
            if (date_from_string(&adate, bname) != SUCCESS){
                printf("getting date of ARD failed (%s)\n", bname);
                exit(FAILURE);
            }
            char outdir[NPOW_10];
            snprintf(outdir, NPOW_10, "%s/X%04d_Y%04d", phl->d_higher, tileX, tileY);

            ardOneDate * ard=new ardOneDate(adate,fname,outdir);
            mVProdutsOK.push_back(ard);
        }
    }


}

bool dc::L2ARDexist(){
    return std::filesystem::exists(dirName);
}

void dc::detectScolyte(){
    std::cout << "datacube tile " <<name << std::endl;
    std::for_each(
        mVProdutsOK.begin(),
        mVProdutsOK.end(),
        [](ardOneDate * t)
        {
            t->computeNormaliseCR();
            t->masqueSpecifique();
            //t->normaliseCR();
        });
    analyseTS();
}

void dc::analyseTS(){

    if (openDS()){
        int nb = mVProdutsOK.size();
        int c(0);
        int nbStep=10;
        int step=mY/nbStep;
        int count(0);

        for ( int row = 0; row < mY; row++ ){
            if( mDSmaskR1 != NULL && mDSmaskR1->GetRasterBand(1)->GetYSize() > row && row >=0){
                mDSmaskR1->GetRasterBand(1)->RasterIO( GF_Read, 0, row, mX, 1, scanLineR1, mX,1, GDT_Float32, 0, 0 );
            }else {
                std::cout << "readMasqLine R1 ; failed " << std::endl;
            }
#pragma omp parallel //num_threads(8)
            {
#pragma omp for
                for (ardOneDate * t : mVProdutsOK){
                    t->readCRnormLine(row);
                    t->readMasqLine(row);
                    t->computeCodeLine();
                }
                std::vector<int> aVCol;
                for (int col=0 ; col<mX;col++){
                    if (scanLineR1[col]==1){aVCol.push_back(col);}
                }

#pragma omp for
                for (int col : aVCol){

                    TS1Pos ts(row,col,&mYs,nb, mVProdutsOK);
                    for (const ardOneDate * t : mVProdutsOK){
                        ts.add1Date(t->getymdPt(),t->scanLineCode[col]);
                    }
                    if (col==412 && row==407){mPrintDetail=1;}
                    ts.nettoyer();
                    ts.analyse();
                    if (col==412 && row==407){mPrintDetail=0;}
                    writeRes1pos(&ts);

                }
            }// end pragma
            c++;
            if (c%step==0){
                count++;
                std::cout << count*nbStep << "%..." << std::endl;
            }
        }

    }
    closeDS();
}

bool dc::openDS(){
    std::cout << "ouverture de tout les raster de la TS" << std::endl;
    bool aRes(1);
    const char *pszFormat = "MEM";
    GDALDriver *pDriver= GetGDALDriverManager()->GetDriverByName(pszFormat);
    const char * ch="immem";
    char aname[NPOW_10];
    snprintf(aname, NPOW_10, "%s/X%04d_Y%04d/", phl->d_mask,tileX,tileY);
    if(!boost::filesystem::exists(aname)){boost::filesystem::create_directory(aname);}

    if (!boost::filesystem::exists(getNameMasque())){
        GDALDataset * aDS= (GDALDataset *) GDALOpen( mVProdutsOK.at(0)->fname.c_str(), GA_ReadOnly );
        const char *pszFormat = "GTiff";
        GDALDriver *poDriver = GetGDALDriverManager()->GetDriverByName(pszFormat);
        GDALDataset * poDstDS= poDriver->Create(getNameMasque().c_str(), mVProdutsOK.at(0)->mXSize,mVProdutsOK.at(0)->mYSize, 1, GDT_Byte , NULL);
        poDstDS->SetProjection( aDS->GetProjectionRef() );
        double transform[6];
        aDS->GetGeoTransform(transform);
        poDstDS->SetGeoTransform( transform );
        //float *scanPix = (float *) CPLMalloc( sizeof( float ) * 1 );
        //scanPix[0] = 1;
        //poDstDS->GetRasterBand(1)->RasterIO( GF_Write, 0, 0, mVProdutsOK.at(0)->mXSize, mVProdutsOK.at(0)->mYSize, scanPix, mVProdutsOK.at(0)->mXSize, mVProdutsOK.at(0)->mYSize,GDT_Byte, 0, 0 );
        poDstDS->GetRasterBand(1)->Fill(1);
        GDALClose(aDS);
        GDALClose(poDstDS);
        //CPLFree(scanPix);
    }
    GDALDataset * mask=(GDALDataset *) GDALOpen( getNameMasque().c_str(), GA_ReadOnly );
    if (mask==NULL){
        std::cout << "masque EP pas lu correctement" << std::endl;
        return 0;
    }

    mDSmaskR1= pDriver->CreateCopy( ch,mask,FALSE, NULL,NULL, NULL );


    mX=mask->GetRasterBand(1)->GetXSize();
    mY=mask->GetRasterBand(1)->GetYSize();
    scanPix=(float *) CPLMalloc( sizeof( float ) * 1 );
    scanLineR1=(float *) CPLMalloc( sizeof( float ) * mY );
    if( mDSmaskR1 == NULL){
        std::cout << "masque EP pas chargé correctement" << std::endl;
        return 0;
    }
    int c(0);
    for (ardOneDate * t : mVProdutsOK){
        // si une seule tuile pose un problème lors du chargement des dataset, on annule tout les traitement
        if (!t->openDS()){
            // fermer tout les datasets des tuiles déjà passée en revue précédemment
            for (int i(0);i<c;i++){
                mVProdutsOK.at(i)->closeDS();
            }
            aRes=0;
            break;
        }
        c++;
    }
    if (aRes==0){
        std::cout << "il manque certaines carte dans la série temporelle" << std::endl;
    } else {
        const char *pszFormat = "MEM";
        GDALDriver * pDriver = GetGDALDriverManager()->GetDriverByName(pszFormat);
        if( pDriver != NULL )
        {
            if (mDebug){std::cout << " création des couches résultats" << std::endl;}
            for (int y : mYs){
                std::string output="toto";
                const char *out=output.c_str();
                GDALDataset  * ds = pDriver->CreateCopy(out,mDSmaskR1,FALSE, NULL,NULL, NULL );
                mMapResults.emplace(std::make_pair(y,ds));
                mSL.emplace(std::make_pair(y,(float *) CPLMalloc( sizeof( float ) * mY )));
            }
        }
        std::cout << "done" << std::endl;
    }
    return aRes;
}

void dc::closeDS(){
    std::cout << "fermeture de tout les raster de la TS" << std::endl;
    for (ardOneDate * t : mVProdutsOK){
        t->closeDS();
    }
    if( mDSmaskR1 != NULL){ GDALClose( mDSmaskR1 );}
    CPLFree(scanPix);
    const char *pszFormat = "GTiff";
    GDALDriver * pDriver = GetGDALDriverManager()->GetDriverByName(pszFormat);
    for (auto kv : mMapResults){
        GDALDataset  * ds = pDriver->CreateCopy(getNameES(kv.first).c_str(),kv.second,FALSE, NULL,NULL, NULL );
        //copyStyleES(getNameES(kv.first));
        GDALClose(kv.second);
        GDALClose(ds);
    }
    CPLFree(scanLineR1);
    for (auto kv : mSL){
        CPLFree(kv.second);
    }
}

void dc::writeRes1pos(TS1Pos * ts) const{
    float * scanPix2=(float *) CPLMalloc( sizeof( float ) * 1 );
    for (int y : mYs){
        scanPix2[0]=ts->mVRes.at(y);
        mMapResults.at(y)->GetRasterBand(1)->RasterIO( GF_Write,  ts->mV,ts->mU,1,1,scanPix2 , 1, 1,GDT_Float32, 0, 0 );
    }
    CPLFree(scanPix2);
}

