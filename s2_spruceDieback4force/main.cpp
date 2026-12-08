#include <iostream>
#include "../source/cataloguesco.h"
#include "../source/reportings2.h"
#include <execution>
#include <boost/filesystem.hpp>
#include "../../force/src/modules/cross-level/string-cl.h"
#include "dc_barkbeetle.h"
#include "jansson.h"
#include "../../force-grf/src/modules/higher-level/param-hl.h"

using namespace std;
using namespace std::chrono;

extern std::string EP_mask_path;
extern std::string globResXYTest;
extern double seuilCR;
extern bool docleanTS1pos;
extern bool doAnaTS;
extern double Xdebug;
extern double Ydebug;
extern bool debugDetail;
extern bool overw;
extern int nbDaysStress;
extern bool mDebug;
extern std::string XYtestFile;

extern double a1;
extern double b1;
extern double b2;
extern double b3;
extern double b4;

void readXML(std::string aXMLfile);

int main(int argc, char *argv[])
{

    GDALAllRegister();
    po::options_description desc("Allowed options");
    desc.add_options()
            ("help", "affiche l'aide ci-dessous")
            ("param_hl", po::value< std::string>()->required(), "fichier de paramètre force hl")
            ("xmlIn", po::value< std::string>()->required(), "Fichier xml contenant les paramètres pour l'application s2 time serie")
            ("srCR", po::value<double>(), "seuil ratio CRswir à partir duquel on détecte un stress. Defaut 1.4")
            ("nbJourStress", po::value<int>(), "nombre du jours seuil à partir dusquel on n'envisage plus un retour à la normal pour un stress temporaire pronlongé. Default 90")
            ("XYtest", po::value<std::vector<double> >()->multitoken(), "coordonnée d'un point pour lequel on va faire tourner l'analyse temporelle avec de nombreuses information écrite dans la console qui serviront à améliorer les filtres sur les valeurs d'état sanitaire de la TS. Attention, EPSG est 32631 (UTM 31N)")
            ("XYtestIn", po::value< std::string>(), "Fichier texte séparateur virgule avec col 1 = id col 2=X et col3=Y, epsg 32631 (UTM 31N), on effectue l'analyse en mode Test sur tout ces points là")
            ("XYtestOut", po::value< std::string>(), "fichier texte ou sauver les résultats de XYTest sur un point.")
            ("testDetail", po::value<bool>(), "pour le test sur une position, affichage ou non des valeurs de toutes les bandes ou juste les valeurs d'état, def true")
            ("debug", po::value<bool>(), "si true, le logiciel est plus bavard, ça aide pour débugger")
            ("o", po::value<bool>(), "si true, overwrite des résultats")
            ;

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);

    if (vm.count("help")) {
        cout << desc << "\n";
        return 1;
    }

    if (vm.count("o")) {overw= vm["o"].as<bool>();}

    // lis les options des paramètres qui sont dans un fichier xml
    readXML(vm["xmlIn"].as<std::string>());

    GDALAllRegister();
    par_hl_t    *phl= allocate_param_higher();
    copy_string(phl->f_par, NPOW_10, vm["param_hl"].as<std::string>().c_str());
       if (parse_param_higher(phl) == FAILURE){
           printf("Reading parameter file failed!\n"); return FAILURE;}

    dcs allcube(phl);
    allcube.detectScolyte();

    free_param_higher(phl);

    return 0;
}


void readXML(std::string aXMLfile){

    if ( !boost::filesystem::exists( aXMLfile ) ){ std::cout << " fichier " << aXMLfile << " n'existe pas " << std::endl;} else {
        std::cout << " read params " << std::endl;
        xml_document<> doc;
        xml_node<> * root_node;
        xml_node<> * cur_node;
        std::ifstream theFile (aXMLfile);
        std::vector<char> buffer((std::istreambuf_iterator<char>(theFile)), std::istreambuf_iterator<char>());
        buffer.push_back('\0');
        doc.parse<0>(&buffer[0]);
        root_node = doc.first_node("params");

        cur_node = root_node->first_node("path_otb");
        if (cur_node){path_otb=cur_node->value();} else {std::cout << " pas path_otb dans fichier xml" << std::endl;}

        cur_node = root_node->first_node("nbDaysStress");
        if (cur_node){nbDaysStress=std::stoi(cur_node->value());
            std::cout << "nombre de jour de stress premis : " << nbDaysStress << std::endl;} else {std::cout << " pas nbDaysStress dans fichier xml" << std::endl;}
            
        cur_node = root_node->first_node("srCR");
        if (cur_node){seuilCR=std::stod(cur_node->value());} else {std::cout << " pas srCR dans fichier xml" << std::endl;}


        cur_node = root_node->first_node("harmo_a1");
        if (cur_node){a1=std::stod(cur_node->value());} else {std::cout << " pas harmo_a1 dans fichier xml" << std::endl;}
        cur_node = root_node->first_node("harmo_b1");
        if (cur_node){b1=std::stod(cur_node->value());} else {std::cout << " pas harmo_b1 dans fichier xml" << std::endl;}
        cur_node = root_node->first_node("harmo_b2");
        if (cur_node){b2=std::stod(cur_node->value());} else {std::cout << " pas harmo_b2 dans fichier xml" << std::endl;}
        cur_node = root_node->first_node("harmo_b3");
        if (cur_node){b3=std::stod(cur_node->value());} else {std::cout << " pas harmo_b3 dans fichier xml" << std::endl;}
        cur_node = root_node->first_node("harmo_b4");
        if (cur_node){b4=std::stod(cur_node->value());} else {std::cout << " pas harmo_b4 dans fichier xml" << std::endl;}
        std::cout << " done" << std::endl;
    }
}
