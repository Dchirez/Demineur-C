#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#endif

// Codes couleurs ANSI
#define RESET_COLOR     "\033[0m"
#define BLANC           "\033[37m"
#define VERT            "\033[32m"
#define BLEU            "\033[34m"
#define JAUNE           "\033[33m"
#define ORANGE          "\033[38;5;208m"  // Orange (256 couleurs)
#define ROUGE           "\033[31m"
#define BLEU_FONCE      "\033[38;5;21m"   // Bleu foncé (256 couleurs)
#define ROUGE_FONCE     "\033[38;5;88m"   // Rouge foncé (256 couleurs)
#define VIOLET          "\033[35m"
#define FOND_ROUGE      "\033[41m"        // Fond rouge pour les bombes
#define GRAS            "\033[1m"         // Texte en gras

// Constantes du jeu
#define LARGEUR 15
#define HAUTEUR 15
#define RATIO_MINES 0.18  // % de mines (ratio optimal pour 15x15)

// etats des cases
#define CACHE 0
#define REVELE 1
#define DRAPEAU 2

// Contenu des cases
#define VIDE 0
#define MINE -1

// Structure principale du jeu
typedef struct {
    int grille[HAUTEUR][LARGEUR];        // Contenu des cases (mines et chiffres)
    int etat[HAUTEUR][LARGEUR];          // etat d'affichage des cases
    int largeur;
    int hauteur;
    int nb_mines;
    int nb_drapeaux;
    bool jeu_fini;
    bool victoire;
    bool premier_clic;                   // Nouveau : pour savoir si c'est le premier clic
} Demineur;

// Prototypes des fonctions
void initialiser_jeu(Demineur* jeu);
int calculer_nb_mines(int largeur, int hauteur);
void generer_grille(Demineur* jeu, int start_x, int start_y);
void placer_mines(Demineur* jeu, int zone_x, int zone_y);
void calculer_chiffres(Demineur* jeu);
void afficher_grille(Demineur* jeu, bool debug);
const char* obtenir_couleur_chiffre(int chiffre);
void afficher_case_coloree(int valeur, bool est_mine, bool debug);
void activer_couleurs_windows();
bool coordonnees_valides(Demineur* jeu, int x, int y);
int compter_mines_adjacentes(Demineur* jeu, int x, int y);
void reveler_case(Demineur* jeu, int x, int y);
void reveler_cases_vides(Demineur* jeu, int x, int y);
void poser_drapeau(Demineur* jeu, int x, int y);
void retirer_drapeau(Demineur* jeu, int x, int y);
bool verifier_victoire(Demineur* jeu);
void jouer(Demineur* jeu);
void afficher_menu();
char lire_commande();
bool est_dans_zone_securisee(int x, int y, int zone_x, int zone_y);

// Active le support des couleurs ANSI sur Windows
    void activer_couleurs_windows() {
    #ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD dwMode = 0;
        GetConsoleMode(hOut, &dwMode);
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    #endif
    }

// Calcule le nombre de mines basé sur le ratio et les dimensions
int calculer_nb_mines(int largeur, int hauteur) {
    int total_cases = largeur * hauteur;
    int nb_mines = (int)(total_cases * RATIO_MINES + 0.5); // +0.5 pour arrondir

    // Assurer un minimum de mines et laisser de la place pour la zone sécurisée 3x3
    int min_mines = (total_cases >= 100) ? 10 : 5;
    int max_mines = total_cases - 9; // -9 pour la zone sécurisée

    if (nb_mines < min_mines) nb_mines = min_mines;
    if (nb_mines > max_mines) nb_mines = max_mines;

    return nb_mines;
}

int main() {
    // Activer les couleurs sur Windows
    activer_couleurs_windows();

    srand(time(NULL)); // Initialisation du generateur aleatoire

    Demineur jeu;
    initialiser_jeu(&jeu);

    printf("%s=== DeMINEUR ===%s\n", BLEU, RESET_COLOR);
    printf("Grille: %s%dx%d%s avec %s%d mines%s (%.1f%%)\n",
           VERT, jeu.largeur, jeu.hauteur, RESET_COLOR,
           ROUGE, jeu.nb_mines, RESET_COLOR,
           (float)jeu.nb_mines / (jeu.largeur * jeu.hauteur) * 100);
    printf("%sLa grille se generera automatiquement au premier clic!%s\n\n", JAUNE, RESET_COLOR);

    jouer(&jeu);

    return 0;
}

// Initialise la structure du jeu (sans generer la grille)
void initialiser_jeu(Demineur* jeu) {
    jeu->largeur = LARGEUR;
    jeu->hauteur = HAUTEUR;
    jeu->nb_mines = calculer_nb_mines(jeu->largeur, jeu->hauteur);
    jeu->nb_drapeaux = 0;
    jeu->jeu_fini = false;
    jeu->victoire = false;
    jeu->premier_clic = true; // Premier clic pas encore effectue

    // Initialisation des grilles (tout vide au debut)
    for (int i = 0; i < jeu->hauteur; i++) {
        for (int j = 0; j < jeu->largeur; j++) {
            jeu->grille[i][j] = VIDE;
            jeu->etat[i][j] = CACHE;
        }
    }

    // Pas de generation de grille ici - elle se fera au premier clic
}

// Affiche une case avec les couleurs appropriÃ©es
void afficher_case_coloree(int valeur, bool est_mine, bool debug) {
    if (debug && est_mine) {
        // Bombe en mode debug : fond rouge + texte blanc gras
        printf("%s%s * %s", FOND_ROUGE, GRAS, RESET_COLOR);
    } else if (est_mine) {
        // Bombe rÃ©vÃ©lÃ©e : fond rouge + texte blanc gras
        printf("%s%s * %s", FOND_ROUGE, GRAS, RESET_COLOR);
    } else if (valeur == 0) {
        // Case vide : pas de couleur
        printf("   ");
    } else {
        // Chiffre colorÃ©
        printf("%s%s %d %s", obtenir_couleur_chiffre(valeur), GRAS, valeur, RESET_COLOR);
    }
}

// Genere la grille en fonction du premier clic de l'utilisateur
void generer_grille(Demineur* jeu, int start_x, int start_y) {
    // Reinitialiser la grille
    for (int i = 0; i < jeu->hauteur; i++) {
        for (int j = 0; j < jeu->largeur; j++) {
            jeu->grille[i][j] = VIDE;
        }
    }

    // Placer les mines en evitant la zone de securite
    placer_mines(jeu, start_x, start_y);

    // Calculer les chiffres
    calculer_chiffres(jeu);

    printf("%sGrille generee avec une zone securisee en (%d, %d)!%s\n", VERT, start_x, start_y, RESET_COLOR);
}

// Verifie si une position est dans la zone securisee (3x3 autour du premier clic)
bool est_dans_zone_securisee(int x, int y, int zone_x, int zone_y) {
    return (x >= zone_x - 1 && x <= zone_x + 1 &&
            y >= zone_y - 1 && y <= zone_y + 1);
}

// Place les mines aleatoirement en evitant la zone securisee
void placer_mines(Demineur* jeu, int zone_x, int zone_y) {
    int mines_placees = 0;

    while (mines_placees < jeu->nb_mines) {
        int x = rand() % jeu->hauteur;
        int y = rand() % jeu->largeur;

        // Verifier qu'il n'y a pas deja une mine et qu'on n'est pas dans la zone securisee
        if (jeu->grille[x][y] != MINE && !est_dans_zone_securisee(x, y, zone_x, zone_y)) {
            jeu->grille[x][y] = MINE;
            mines_placees++;
        }

        // Securite : si on ne peut pas placer toutes les mines (grille trop petite)
        // on reduit le nombre de mines
        static int tentatives = 0;
        tentatives++;
        if (tentatives > jeu->hauteur * jeu->largeur * 10) {
            printf("%sAttention: Nombre de mines reduit pour permettre la zone securisee.%s\n", ORANGE, RESET_COLOR);
            jeu->nb_mines = mines_placees;
            break;
        }
    }
}

// Calcule les chiffres pour chaque case (nombre de mines adjacentes)
void calculer_chiffres(Demineur* jeu) {
    for (int i = 0; i < jeu->hauteur; i++) {
        for (int j = 0; j < jeu->largeur; j++) {
            if (jeu->grille[i][j] != MINE) {
                jeu->grille[i][j] = compter_mines_adjacentes(jeu, i, j);
            }
        }
    }
}

// Retourne la couleur ANSI correspondant a un chiffre
const char* obtenir_couleur_chiffre(int chiffre) {
    switch (chiffre) {
        case 1: return VERT;
        case 2: return BLEU;
        case 3: return JAUNE;
        case 4: return ORANGE;
        case 5: return ROUGE;
        case 6: return BLEU_FONCE;
        case 7: return ROUGE_FONCE;
        case 8: return VIOLET;
        default: return BLANC;
    }
}

// Compte le nombre de mines adjacentes a une case
int compter_mines_adjacentes(Demineur* jeu, int x, int y) {
    int count = 0;

    // Parcourir les 8 cases adjacentes
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue; // Ne pas compter la case elle-mÃªme

            int nx = x + dx;
            int ny = y + dy;

            if (coordonnees_valides(jeu, nx, ny) && jeu->grille[nx][ny] == MINE) {
                count++;
            }
        }
    }

    return count;
}

// Verifie si les coordonnees sont dans les limites de la grille
bool coordonnees_valides(Demineur* jeu, int x, int y) {
    return (x >= 0 && x < jeu->hauteur && y >= 0 && y < jeu->largeur);
}

// Affiche la grille de jeu
void afficher_grille(Demineur* jeu, bool debug) {
    printf("\n   ");
    for (int j = 0; j < jeu->largeur; j++) {
        printf("%s%2d %s", BLANC, j, RESET_COLOR);
    }
    printf("\n");

    for (int i = 0; i < jeu->hauteur; i++) {
        printf("%s%2d %s", BLANC, i, RESET_COLOR);
        for (int j = 0; j < jeu->largeur; j++) {
            if (debug) {
                // Mode debug : affiche tout le contenu avec couleurs
                afficher_case_coloree(jeu->grille[i][j], jeu->grille[i][j] == MINE, true);
            } else {
                // Mode normal : affiche selon l'etat
                switch (jeu->etat[i][j]) {
                    case CACHE:
                        printf(" . ");
                        break;
                    case REVELE:
                        afficher_case_coloree(jeu->grille[i][j], jeu->grille[i][j] == MINE, false);
                        break;
                    case DRAPEAU:
                        printf("%s%s F %s",FOND_ROUGE, GRAS, RESET_COLOR); // Drapeau en jaune
                        break;
                }
            }
        }
        printf("\n");
    }
    printf("\n%sMines restantes: %d%s\n", BLANC, jeu->nb_mines - jeu->nb_drapeaux, RESET_COLOR);

    if (jeu->premier_clic) {
        printf("%s>> Faites votre premier clic pour generer la grille! <<%s\n", JAUNE, RESET_COLOR);
    }
}

// Revele une case
void reveler_case(Demineur* jeu, int x, int y) {
    if (!coordonnees_valides(jeu, x, y) || jeu->etat[x][y] != CACHE) {
        return;
    }

    // Generer la grille maintenant
    if (jeu->premier_clic) {
        generer_grille(jeu, x, y);
        jeu->premier_clic = false;
    }

    jeu->etat[x][y] = REVELE;

    // Si c'est une mine, le jeu se termine (ne devrait pas arriver au premier clic)
    if (jeu->grille[x][y] == MINE) {
        jeu->jeu_fini = true;
        jeu->victoire = false;
        printf("%sBOOM! Vous avez touche une mine!%s\n", ROUGE_FONCE, RESET_COLOR);
        return;
    }

    // Si c'est une case vide (0), reveler les cases adjacentes
    if (jeu->grille[x][y] == 0) {
        reveler_cases_vides(jeu, x, y);
    }

    // Verifier si le joueur a gagne
    if (verifier_victoire(jeu)) {
        jeu->jeu_fini = true;
        jeu->victoire = true;
        printf("%sFelicitations! Vous avez gagne!%s\n", VERT, RESET_COLOR);
    }
}

// RÃ©vÃ¨le automatiquement les cases vides adjacentes
void reveler_cases_vides(Demineur* jeu, int x, int y) {
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue;

            int nx = x + dx;
            int ny = y + dy;

            if (coordonnees_valides(jeu, nx, ny) && jeu->etat[nx][ny] == CACHE) {
                jeu->etat[nx][ny] = REVELE;

                // Recursion si la case adjacente est aussi vide
                if (jeu->grille[nx][ny] == 0) {
                    reveler_cases_vides(jeu, nx, ny);
                }
            }
        }
    }
}

// Pose un drapeau sur une case
void poser_drapeau(Demineur* jeu, int x, int y) {
    if (!coordonnees_valides(jeu, x, y) || jeu->etat[x][y] != CACHE) {
        printf("Impossible de poser un drapeau ici.\n");
        return;
    }

    jeu->etat[x][y] = DRAPEAU;
    jeu->nb_drapeaux++;
    printf("%sDrapeau pose en (%d, %d)%s\n", VERT, x, y, RESET_COLOR);
}

// Retire un drapeau d'une case
void retirer_drapeau(Demineur* jeu, int x, int y) {
    if (!coordonnees_valides(jeu, x, y) || jeu->etat[x][y] != DRAPEAU) {
        printf("Aucun drapeau Ã  retirer ici.\n");
        return;
    }

    jeu->etat[x][y] = CACHE;
    jeu->nb_drapeaux--;
    printf("%sDrapeau retire de (%d, %d)%s\n", ORANGE, x, y, RESET_COLOR);
}

// Verifie si le joueur a gagne
bool verifier_victoire(Demineur* jeu) {
    for (int i = 0; i < jeu->hauteur; i++) {
        for (int j = 0; j < jeu->largeur; j++) {
            // Si une case non-mine n'est pas revelee, le jeu continue
            if (jeu->grille[i][j] != MINE && jeu->etat[i][j] != REVELE) {
                return false;
            }
        }
    }
    return true;
}

// Affiche le menu des commandes
void afficher_menu() {
    printf("\n%s--- COMMANDES ---%s\n", BLEU, RESET_COLOR);
    printf("%sr x y%s : Reveler la case (x, y)\n", VERT, RESET_COLOR);
    printf("%sf x y%s : Poser/retirer un drapeau en (x, y)\n", JAUNE, RESET_COLOR);
    printf("%sd    %s : Afficher en mode debug\n", ORANGE, RESET_COLOR);
    printf("%sh    %s : Afficher cette aide\n", VIOLET, RESET_COLOR);
    printf("%sq    %s : Quitter le jeu\n", ROUGE, RESET_COLOR);
    printf("%sCommande: %s", BLANC, RESET_COLOR);
}

// Lit une commande depuis l'entree utilisateur
char lire_commande() {
    char cmd;
    scanf(" %c", &cmd);
    return cmd;
}

// Boucle principale du jeu
void jouer(Demineur* jeu) {
    char commande;
    int x, y;

    while (!jeu->jeu_fini) {
        afficher_grille(jeu, false);
        afficher_menu();

        commande = lire_commande();

        switch (commande) {
            case 'r': // Reveler une case
                printf("Coordonnees (x y): ");
                if (scanf("%d %d", &x, &y) == 2) {
                    reveler_case(jeu, x, y);
                } else {
                    printf("Coordonnees invalides.\n");
                    // Nettoyer le buffer d'entree
                    while (getchar() != '\n');
                }
                break;

            case 'f': // Poser/retirer un drapeau
                if (jeu->premier_clic) {
                    printf("%sVous devez d'abord reveler une case (commande 'r') pour generer la grille!%s\n", ROUGE, RESET_COLOR);
                    break;
                }
                printf("Coordonnees (x y): ");
                if (scanf("%d %d", &x, &y) == 2) {
                    if (jeu->etat[x][y] == CACHE) {
                        poser_drapeau(jeu, x, y);
                    } else if (jeu->etat[x][y] == DRAPEAU) {
                        retirer_drapeau(jeu, x, y);
                    } else {
                        printf("Case deja revelee.\n");
                    }
                } else {
                    printf("Coordonnees invalides.\n");
                    while (getchar() != '\n');
                }
                break;

            case 'd': // Mode debug
                if (jeu->premier_clic) {
                    printf("%sLa grille n'est pas encore generee! Faites d'abord un clic.%s\n", ROUGE, RESET_COLOR);
                } else {
                    printf("%s--- MODE DEBUG ---%s\n", VIOLET, RESET_COLOR);
                    afficher_grille(jeu, true);
                }
                break;

            case 'h': // Aide
                // Le menu est dÃ©jÃ  affichÃ©
                break;

            case 'q': // Quitter
                jeu->jeu_fini = true;
                printf("%sMerci d'avoir joue!%s\n", BLEU, RESET_COLOR);
                break;

            default:
                printf("Commande inconnue. Tapez 'h' pour l'aide.\n");
                break;
        }
    }

    // Afficher le resultat final
    if (jeu->victoire) {
        afficher_grille(jeu, false);
    } else if (!jeu->victoire && jeu->jeu_fini) {
        printf("%s--- GRILLE FINALE ---%s\n", ROUGE_FONCE, RESET_COLOR);
        afficher_grille(jeu, true);
    }
}