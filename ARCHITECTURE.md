## Architecture du projet de Systèmes d'exploitation 5
## Par LONG Dalenne, GIORDANINO Léa, et TABARY Julia

Sommaire :
1. Structures de données
2. Architecture globale
3. Problèmes rencontrés et stratégies adoptées

## 1.Structures de données
1. Structures imposées (rappels pour la suite)

    a. timing : minutes représentées en uint64_t, heures en uint32_t et jours en uint8_t, dans les trois cas, on stocke le timing via les bits

    b. string : représentées par un uint32_t qui indique de combien de caractères est constitué le string, et d'un tableau de uint8_t qui représentent un à un les caractères de la chaîne de caractère

    c. argument : représenté par un uint32_t pour indiquer le nombre de mots dans l'argument, et un string*, chaque &(string+i) représentant un mot

2. Les tâches

    Deux types de tâches : les tâches "principales" et les sous-tâches : 

    a. Les tâches principales : celles qui sont soit des tâches simples, soit la tâche au sommet de l'arborescence d'une tâche séquentielle, représentées par la structure task, par une commande, le timing (voir ci-dessous) et leur ID (uint64_t). Pour simplifier la vérification de si une tache doit être exécutée, elles étaient renvoyées sous la forme d'un task**, avec la méthode parcoursTasks, située dans src/erraid/recup_tache.c.
        
    b. Les sous-tâches : représentées par la structure command, avec leur type en uint16_t, puis, en fonction de celui-ci, s'il s'agit d'une commande simple, de son argument argv et sinon par un uint32_t indiquant le nombre de sous-commandes et un command** pour représenter les sous-taches, recursivement.

3. Les structures d'interactions avec les tubes

    On retrouve ici la structure request et la structure reply

    a. request : une structure très variée en fonction de quelle requête il s'agit, créée via une union d'options, qui prend toujours un uint16_t qui contient l'opcode qui permet de savoir quelle option on exécute.

    b. reply : très similaire à la struct request, contient également toujours l'opcode, et le code de retour (soit ok soit er pour erreur), puis varie en fonction de quelle réponse il s'agit (par exemple on n'a pas les mêmes informations pour -c ou -x), et du code de retour (s'il y en a plusieurs de possible).

    c. run : utile pour -x, stocke les informations des time-exitcode dans un uint64_t (pour le time) et uint16_t (pour le exitcode).


## 2. Architecture globale

Notre code se sépare en deux sous-dossiers de src/ : erraid/ et tadmor/. La majorité des fichiers .c sont situés dans erraid/, sauf ceux qui font sens dans tadmor :
    
a. erraid :     

- tout ce qui est nécessaire à la récupération des taches dans l'aborescence tasks/; 
- l'exécution des taches, et le remplissage des fichiers qui vont avec;
- l'exécution des options de création/suppression de taches
- l'exécution des options consultatives (donc récupération des informations à renvoyer au client)
- l'exécution de l'arrêt du démon
- les méthodes associées au tube de réponses
- ainsi que des fichiers .c permettant la séparation du code

b. tadmor : en plus de tadmor.c lui-même, il y a

- toutes les méthodes associées au tube de requête
- "l'exécution" des options, donc l'affichage des réponses par le client
- des méthodes nécessaires à tadmor, réparties dans plusieurs fichiers .c pour plus de clarté

On retrouve également le dossier tasks dans src/, pour tester -R

A la racine du dossier, on retrouve également le dossier include, où sont stockés tous les headers, avec les définitons des méthodes et les structures

## 3. Problèmes rencontrés et stratégies adoptées

1. Jalon 1 : 
    Problèmes principaux : parcours de l'aborescence et implémentation des sous-taches dans un ordre données
    Solutions : se baser (pour le parcours) sur le TP6 (et notamment findp) et pour le tri des tâches garder les id des sous-tâches, tri par insertion

2. Jalon 2 : 
    Problèmes principaux : la communication entre les tubes et ne pas bloquer l'exécution des tâches, dans erraid
    Solutions : tentatives d'ouvrir les tubes en non-bloquant, puis fork() qui sépare l'exécution des tâches de la communication entre erraid et tadmor

3. Dernier "jalon" : 
    Problèmes principaux : communication entre les tubes de certaines informations, telles que -m, -H etc. et -P pour déplacer les pipes après avoir démarré erraid.
    Solutions : protocole d'envoi qui ne diffère que par les valeurs envoyées (pour le 1er problème);
        passer par les signaux pour indiquer à erraid un changement d'état

