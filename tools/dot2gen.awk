########################################################################
#                                         Cyril Gavoille - Mai 2015
#
#  Usage :
#
#  (1)     nop fichier_dot | awk -f dot2gen.awk [-v rename=1 simple=1 noloop=1]
#  (2)     cat fichier_dot | awk -f dot2gen.awk [-v rename=1 simple=1 noloop=1]
#  (3)     awk -f dot2gen.awk [-v rename=1 simple=1 noloop=1] fichier_dot
#
#  Transforme le format dot de GraphViz en format standard de gengraph
#  et l'affiche sur la sortie standard. L'utilitaire "nop" de GraphViz
#  permet de standardiser le format du graphe.
#
#  Options :
#  - rename=1 : permet de renuméroter les sommets par des entiers de 0
#    à n-1 où n est le nombre de sommets du graphe.
#  - simple=1 : permet d'enlever les arêtes doubles u-v ou v-u
#    éventuelles (seulement si non orienté).
#  - noloop=1 : supprime les boucles u->u ou u-u.
#
#  Le script gère le cas :
#  - des graphes orientés ( a --> b; )
#  - les arêtes en chemin ( a -- b -- c; )
#  - les sommets isolés ( a; )
#  - les noms de sommets non numériques ( "toto" -> "titi22"; )
#
#  Les groupements d'arêtes comme "a--(b;c;);" ne sont pas gérés, mais
#  "nop" effectue un dégroupement. Par défaut, le nom des sommets est
#  laissé comme à l'origine. Il n'est pas converti en entier comme il
#  se doit pour le format standard de gengraph.
#
#  Le script ne marche pas correctement si le nom des sommets ne suit
#  pas l'expression régulière /[0-9A-Za-z"]+/, comme par exemple :
#
#       "A 0;" -- "B->2";
#
#  Le problème vient du fait que les noms des sommets contiennent des
#  espaces, des ";" ou des "->".
#
########################################################################

BEGIN{
    delete MEM;
    delete NOM;
    N=0;
}

{
    s=$0;                   # pour chaque ligne $0 de l'entrée
    gsub(/[ \t]*/,"",s);    # supprime tous les espaces (dangereux si sommet comme "A B")
    gsub(/\[.*\];/,";",s);  # supprime les attributs clos : a -- b [label="e"];

    # attributs ouverts : a -- b [width=34, \n ... \n ... ];
    if(match(s,/\[/)){
        sub(/\[.*/,"",s);
        $0=s;
        while(!match($0,/\];/)) getline; # efface cette ligne
        $0=s";"substr($0,RSTART+RLENGTH)";" # ligne avec ];
    }

    # mots clés
    if(match(s,/[^;]$/)) s=s";"; # si $0 ne se termine pas par ";"
    if(s=="edge;") next;
    if(s=="node;") next;

    # 1. les arêtes
    while(match(s,/(-[->]){0,1}([0-9A-Za-z"]+)(-[->])([0-9A-Za-z"]+);/)){
        p=substr(s,1,RSTART-1);       # p=préfixe
        e=substr(s,RSTART,RLENGTH-1); # e=l'arête (la dernière du chemin)
        s=substr(s,RSTART+RLENGTH);   # s=suffixe
        if(match(e,/^(-[->])([0-9A-Za-z"]+)/)){ # si e dans un chemin
            p=p substr(e,1,RLENGTH)";";         # modifie le préfixe
            e=substr(e,3); # enlève les deux premiers charactères
        }
        if(rename){ # si option rename
            match(e,/^([0-9A-Za-z"]+)/);        # cherche le 1er sommet
            u=Rename(substr(e,RSTART,RLENGTH)); # renomme en u
            sub(/^([0-9A-Za-z"]+)/,u,e);        # remplace u dans e
            match(e,/([0-9A-Za-z"]+)$/);        # cherche le dernier sommet
            u=Rename(substr(e,RSTART,RLENGTH)); # renomme en u
            sub(/([0-9A-Za-z"]+)$/,u,e);        # remplace dans e
        }
        sub(/--/,"-",e); # arête simple de gengraph
        Out(e);          # affiche l'arête e
        s=p s;           # continue la ligne sans l'arête e
    }

    # 2. les sommets isolés (dans ce qui restent)
    while(match(s,/([0-9A-Za-z"]+);/)){
        p=substr(s,1,RSTART-1);       # p=préfixe
        u=substr(s,RSTART,RLENGTH-1); # u=le sommet
        s=substr(s,RSTART+RLENGTH);   # s=suffixe
        if(rename) u=Rename(u);       # si option rename
        Out(u);                       # affiche le sommet isolé u
        s=p s;                        # continue la ligne sans le sommet u
    }
}


function Out(s,u,v)
# Affiche la chaîne s, si elle n'a pas été déjà affichée. Pour cela on
# stocke chaque chaîne affichée dans la table globale M. Si s=u-v et
# que simple=1, alors on réécrit s en u-v avec u<v pour n'avoir qu'une
# seule occurence des arêtes.
{
    if(simple && match(s,/-[^>]/)){
        u=substr(s,1,RSTART-1);
        v=substr(s,RSTART+1);
        if(v<u) s=v"-"u;
    }

    if(noloop && match(s,/-[>]/)){
        u=substr(s,1,RSTART-1);
        v=substr(s,RSTART+RLENGTH);
        if(u==v) return;
    }
    
    if(!(s in MEM)){
        MEM[s];
        print s;
    }
    return;
}


function Rename(v)
# Teste si le nom v d'un sommet est déjà dans la table globale NOM,
# sinon l'ajoute avec un nouveau nom (et incrémente le compteur global
# N). La fonction renvoie dans tous les cas le nouveau nouveau.
{
    if(!(v in NOM)){
        NOM[v]=N++;
    }
    return NOM[v];
}
