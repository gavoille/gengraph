##########################################################
#
# Vérifie la cohérence entre le code et l'aide de gengraph. Plus
# précisément, vérifie que les graphes et options définis dans gengraph
# apparaissent bien dans l'aide et inversement.
#
##########################################################

BEGIN {
    delete A;
    delete B;
    comment=0;
}

/\/\*/ { if(!comment) comment=1; } # entre dans des commentaires
/\*\// { if(comment) comment=0; } # sort des commentaires

/^\.{4}[^.]/ { # lit les graphes/options contenus dans l'aide
    if(comment){
        match($2, /^(``)?([^`]+)/, line);
        s=line[2];
        #if(s in A) print" >"s"<"; # doublons
        A[s];
    }
}

/^ *if.*EQUAL\("/ { # lit les graphes/options définis dans le code
    if(!comment) {
        t=$0;
        while(match(t,/EQUAL\("/)) {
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
    for(i in A) if(i in B) { delete A[i]; delete B[i]; }

    if(length(A)) {
        print"Graphes ou options présents dans l'aide mais pas dans le code :";
        for(i in A) print" >"i"<";
    }

    if(length(B)) {
        print"Graphes ou options présents dans le code mais pas dans l'aide :";
        for(i in B) print" >"i"<";
    }
}
