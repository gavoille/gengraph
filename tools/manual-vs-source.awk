##########################################################
#
# Vérifie la cohérence entre le code et l'aide de gengraph. Plus
# précisément vérifie que les graphes et options définis dans gengraph
# apparaissent bien dans l'aide et inversement. Vérifie aussi si
# l'aide contient des lignes vides.
#
#   Usage : awk -f manual-vs-source.awk gengraph.c
#
##########################################################

BEGIN{
    delete A;
    delete B;
    comment=0;
}

/\/\*/{ if(comment==0) comment=1; } # entre dans des commentaires
/\*\//{ if(comment==1) comment=0; } # sort des commentaires

/^[\.]{4}$/{ # lit les graphes/options contenus dans l'aide
    if(comment){
        getline;
        if(match($0,/^[ \t]*$/)) print"Ligne "NR" vide dans l'aide.";
    }
}

/^[\.]{4}[^\.]/{ # lit les graphes/options contenus dans l'aide
    if(comment){
        s=$0;
        sub(/^[\.]{4}/,"",s);
        if(match(s,/[ ]/)) s=substr(s,1,RSTART-1);
        if(length(s)==0) print"Espace superflu ligne "NR;
        #if(s in A) print" >"s"<"; # doublons
        A[s];
    }
}

/^[ ]*if.*EQUAL\("/{ # lit les graphes/options définis dans le code
    if(!comment){
        t=$0;
        while(match(t,/EQUAL\("/)){
            t=substr(t,RSTART+7);
            match(t,/"\)/);
            s=substr(t,1,RSTART-1);
            t=substr(t,RSTART+3);
            #if(s in B) print" >"s"<"; # doublons
            B[s];
        }
    }
}

END{
    # enlève ce qui est commun
    for(i in A) if(i in B){ delete A[i]; delete B[i]; }

    if(length(A)){
        print"Graphes ou options présents dans l'aide mais pas dans le code :";
        for(i in A) print" >"i"<";
    }

    if(length(B)){
        print"Graphes ou options présents dans le code mais pas dans l'aide :";
        for(i in B) print" >"i"<";
    }
}
