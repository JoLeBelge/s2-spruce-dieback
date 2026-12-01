#include <iostream>
#include "../source/cataloguesco.h"
#include "../source/reportings2.h"
#include <execution>
#include <boost/filesystem.hpp>
#include "../../force/src/modules/cross-level/string-cl.h"
#include "dc_barkbeetle.h"
#include "jansson.h"
#include "../../force-grf/src/modules/higher-level/param-hl.h"


//#include "date.h"
using namespace std;
using namespace std::chrono;

extern std::string wdRacine;
extern std::string wd;
extern std::string EP_mask_path;
extern std::string globResXYTest;
extern double seuilCR;
extern bool docleanTS1pos;
extern bool doAnaTS;
extern int year_analyse;
extern double Xdebug;
extern double Ydebug;
extern bool debugDetail;
extern bool overw;
extern int nbDaysStress;
extern bool mDebug;
extern std::string XYtestFile;

std::string d1("2016-01-01"),d2("2021-07-11");

void readXML(std::string aXMLfile);

void register_higher(params_t *params, par_hl_t *phl);

int main(int argc, char *argv[])
{

    GDALAllRegister();
    po::options_description desc("Allowed options");
    desc.add_options()
            ("help", "affiche l'aide ci-dessous")
            ("param_hl", po::value< std::string>()->required(), "fichier de paramètre force hl")
            ("dates",  po::value<std::vector<std::string> >()->multitoken(), "date 1 et date 2 pour l'analyse de la série temporelle. Default; début 2016-01-01 et fin =date d'aujourd'hui" )
            ("srCR", po::value<double>(), "seuil ratio CRswir à partir duquel on détecte un stress. Defaut 1.4")
            ("nbJourStress", po::value<int>(), "nombre du jours seuil à partir dusquel on n'envisage plus un retour à la normal pour un stress temporaire pronlongé. Default 90")
            ("XYtest", po::value<std::vector<double> >()->multitoken(), "coordonnée d'un point pour lequel on va faire tourner l'analyse temporelle avec de nombreuses information écrite dans la console qui serviront à améliorer les filtres sur les valeurs d'état sanitaire de la TS. Attention, EPSG est 32631 (UTM 31N)")
            ("XYtestIn", po::value< std::string>(), "Fichier texte séparateur virgule avec col 1 = id col 2=X et col3=Y, epsg 32631 (UTM 31N), on effectue l'analyse en mode Test sur tout ces points là")
            ("XYtestOut", po::value< std::string>(), "fichier texte ou sauver les résultats de XYTest sur un point.")
            ("testDetail", po::value<bool>(), "pour le test sur une position, affichage ou non des valeurs de toutes les bandes ou juste les valeurs d'état, def true")
            ("debug", po::value<bool>(), "si true, le logiciel est plus bavard, ça aide pour débugger")
            ;

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);

    if (vm.count("help")) {
        cout << desc << "\n";
        return 1;
    }

    // lis les options des paramètres qui sont dans un fichier xml
    // attention, il faut gerer le fait qu'on peut rentrer des options à la fois via xml, à la fois via ligne de commande-> eviter les conflicts.
    //il faut également pouvoir changer le chemin d'accès pour chaque tuiles, vu que je ne peux plus les laisser sur un seul et mm disque dur car cela dépassera les 2TB
    //readXML(vm["xmlIn"].as<std::string>());

    GDALAllRegister();

    par_hl_t    *phl= allocate_param_higher();

    copy_string(phl->f_par, NPOW_10, vm["param_hl"].as<std::string>().c_str());

    FILE *fpar;
    char  buffer[NPOW_16] = "\0";
    //int d, w, m, q, y, tmp;
    //double tol = 5e-3;
    phl->params = allocate_params();
    // open parameter file
    if ((fpar = fopen(phl->f_par, "r")) == NULL){
        printf("Unable to open parameter file!\n"); return FAILURE;}
    if (fscanf(fpar, "%s", buffer) < 0){
        printf("No valid parameter file!\n"); return FAILURE;}
    register_higher(phl->params, phl);
    // process line by line
    while (fgets(buffer, NPOW_16, fpar) != NULL) parse_parameter(phl->params, buffer);
    fclose(fpar);


    //phl->d_higher = "toto";
    //phl->f_tile = "/home/jo/Documents/S2/param/allowedTile_spruce.txt";
    //phl->tx[0] = 0;
    //phl->tx[1] = 1;
    //copy_string(phl->f_par, NPOW_10, vm["param_hl"].as<std::string>().c_str());
    //   if (parse_param_higher(phl) == FAILURE){
    //       printf("Reading parameter file failed!\n"); return FAILURE;}

    dcs allcube(phl);
    allcube.detectScolyte();

    free_param_higher(phl);

    return 0;
}

