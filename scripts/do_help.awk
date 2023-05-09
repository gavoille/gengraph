##########################################################
#
# Construit l'aide HTML contenue dans gengraph.c
#
#   Usage : awk -f do_help.awk gengraph.c > gengraph.html
#
##########################################################

BEGIN{
    head="gengraph.head";
    delete ligne;
    n=0;
}

/# ###/,/### #/{ # filtre l'aide
    if(match($0,/# ###/)||match($0,/### #/)) next;
    ligne[n++]=$0;
}

END{

print"<!DOCTYPE html>";
print"<html lang=\"fr\">";
print"<head>";
while((getline s < head)> 0) print s; # ajoute le style
close(head);
print"</head>\n";
print"<body>";

histo=0; # histo=1 ssi on entre dans la partie "historique"
pre=0;   # pre=1 ssi on entre dans <pre>...</pre>
opt=0;   # opt=1 ssi on vient de terminer un </h3>
item=0;  # item=1 ssi on entre dans une liste d'item

for(i=0;i<n;i++){
    s=ligne[i]; # ligne courante

    if(match(s,/© Cyril Gavoille/)){ # première ligne en italique
        print"<i style=\"margin-left:-20px;\">"s"</i>";
        continue;
    }
    
    if(match(s,/gengraph \[-options\] graph/)){ # usage
        print"<h3>"RemoveSpace(s)"</h3>";
        continue;
    }
    
    if((histo==0)&&match(s,/^[.]{5}$/)){ # entre en section historique
        histo=1; pre=0;
        continue;
    }

    if((histo)&&match(s,/^[ ]{7}v/)){ # historique v4.5 ...
        sub(/^[ ]{7}v/,"v",s);
        print"<h3>"RemoveSpace(s)"</h3>";
        print"<pre>"; pre=1;
        continue;
    }

    if(match(s,/^$/)){ # fin de paragraphe
        if(pre){ print"</pre>"; pre=0; continue; } # fin de <pre>
        if(item){ print"</ul>"; item=0; continue; } # fin de <ul>
        if(histo) print"<br>"; else print"<p></p>";
        continue;
    }

    if((pre==0)&&match(s,/^[ ]{7}[ ]*(Ex[0-9]*:|!!!)/)){ # exemple ou <pre>
        gsub(/!!!/,"   ",s); # supprime !!!
        match(s,/Ex[0-9]*( )?:/); # insère le style pour Ex :
        x=substr(s,1,RSTART-1);
        y=substr(s,RSTART,RLENGTH);
        z=substr(s,RSTART+RLENGTH);
        s=x"<span class=ex>"y"</span>"z;
        print"<pre>"s; pre=1;
        continue;
    }

    if((pre==0)&&match(s,/^[ ]{7}[ ]*• /)){ # item d'une liste
        if(item==0){ item=1; print"<ul>"; } # débute la liste
        s=substr(s,1,RLENGTH-4)"<li>"NoInf(substr(s,RLENGTH));
        print s;
        continue;
    }

    if(match(s,/^[A-Z]{2}/)){  # paragraphe <h1>
        print"<h1>"RemoveSpace(s)"</h1>"; pre=0;
        continue;
    }

    if(match(s,/^   [A-Z]{2}/)){ # paragraphe <h2>
        print"<h2>"RemoveSpace(s)"</h2>"; pre=0;
        continue;
    }

    if(match(s,/^[.]{4}./)){ # paragraphe <h3>, option principale
        print"<h3>";
        for(;;){
            sub(/^[.]{4}/,"",s);
            print NoInf(s);
            s=ligne[++i];
            if(match(s,/^[.]{4}./)) print"<br>";
            else break;
        }
        print"</h3>";
        if(!match(s,/^[.]{4}$/)) i--;
        continue;
    }

    if(match(s,/^[.]{4}$/)){ # simple saut de ligne ou option secondaire
        if(item+pre==0) print"<p></p>"; # saut de ligne
        else{
            if(item){ print"</ul>"; item=0; } # simple saut de ligne
            if(pre){ print"</pre>"; pre=0; } # simple saut de ligne
        }
        if(match(ligne[i+1],/^[ ]{7}-[a-z]/)){ # option secondaire
            print"<h4>";
            do print ligne[++i]"<br>";
            while(match(ligne[i+1],/^[ ]{7}-[a-z]/));
            if(match(ligne[i+1],/^[.]{4}$/)) i++;
            print"</h4>";
        }
        continue;
    }

    print NoInf(s);
}

# fin
if(pre){ print"</pre>"; pre=0; }
print"</body>";
print"</html>";
}

function NoInf(s){
    gsub(/</,"\\&lt;",s); # pour éviter la confusion avec <tag ....>
    return s;
}

function RemoveSpace(s){
    sub(/^[ \t]*/,"",s);
    sub(/[ \t]*$/,"",s);
    return s;
}
