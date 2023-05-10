##########################################################
#
# Construit l'aide HTML contenue dans gengraph.c
#
##########################################################

function EscapeHtml(s) {
    gsub(/&/, "\\&amp;", s);
    gsub(/</, "\\&lt;", s);
    gsub(/"/, "\\&quot;", s);
    return s;
}

function GetId(s) {
    gsub(/ /, "_", s);
    return EscapeHtml(s);
}

function SafeGetline(filename) {
    if (!(getline < filename)) {
        $0 = "";
    }
}

function MultilineHeading(regexp, number) {
    if (!match($0, regexp, line)) return 0;
    print "  <h" number ">";
    print "    " EscapeHtml(line[1]);
    SafeGetline(manual);
    while (match($0, regexp, line)) {
        print "    <br/>";
        print "    " EscapeHtml(line[1]);
        SafeGetline(manual);
    }
    print "  </h" number ">";
    return 1;
}

BEGIN {
}

END {
    template = "manual-template.html";
    manual = "../MANUAL.txt";
    history = "../CHANGELOG.txt";

    while ((getline < template) && $0 != "....") print;

    SafeGetline(manual);
    if (match($0, /^(.* )?([^ ]+:\/\/[^ ]+)( .*)?$/, line)) {
        $0 = EscapeHtml(line[1]) "<a href=\"" EscapeHtml(line[2]) "\">" EscapeHtml(line[2]) "</a>" EscapeHtml(line[3]);
    } else {
        $0 = EscapeHtml($0);
    }
    print "  <address>" $0 "</address>";

    while ((getline < template) && $0 != "....") print;

    print "  <ul class=\"toc\">";
    while (getline < manual) {
        if (match($0, /^[^. ]/)) {
            print "    <li class=\"to_h1\"><a href=\"#" GetId($0) "\">" EscapeHtml($0) "</a></li>";
        } else if (match($0, /^   ([^ ].*)$/, line)) {
            $0 = line[1];
            print "    <li class=\"to_h2\"><a href=\"#" GetId($0) "\">" EscapeHtml($0) "</a></li>";
        }
    }
    close(manual);
    getline < history;
    print "    <li class=\"to_h1\"><a href=\"#" GetId($0) "\">" EscapeHtml($0) "</a></li>";
    close(history);
    print "  </ul>";

    SafeGetline(manual);

    while (getline < manual) {
        if (match($0, /^[^. ]/)) {
            print "  <h1 id=\"" GetId($0) "\">" EscapeHtml($0) "</h1>";

        } else if (match($0, /^   ([^ ].*)$/, line)) {
            $0 = line[1];
            print "  <h2 id=\"" GetId($0) "\">" EscapeHtml($0) "</h2>";

        } else if (match($0, /gengraph \[-options\] graph.*$/, line)){ # usage
            print "  <h3>" EscapeHtml(line[0]) "</h3>";

        } else if (MultilineHeading(@/^[.]{4}([^. ].*)$/, 3)) {

        } else if (MultilineHeading(@/^[.]{4}[. ]{3}([^. ].*)$/, 4)) {

        } else if (match($0, /^ {7,}(Ex[0-9]*( )?:|!!!)/)) {
            sub(/!!!/, "   ", $0);
            if (match($0, /^( +)(Ex[0-9]*( )?:)(.+)$/, line)) {
                print "  <pre>" EscapeHtml(line[1]) "<span class=\"ex\">" EscapeHtml(line[2]) "</span>" EscapeHtml(line[4]);
            } else {
                print "  <pre>" EscapeHtml($0);
            }
            SafeGetline(manual);
            while ($0 != "" && $0 != "....") {
                print EscapeHtml($0);
                SafeGetline(manual);
            }
            print "</pre>";

        } else if (match($0, /^( {7,})• (.+)$/, line)) {
            print "  <ul>";
            print "    <li>";
            print line[1] "  " EscapeHtml(line[2]);
            SafeGetline(manual);
            while ($0 != "") {
                if ($0 == "....") {
                    print "      <br/><br/>";
                } else if (match($0, /^( {7,})• (.+)$/, line)) {
                    print "    </li><li>";
                    print line[1] "  " EscapeHtml(line[2]);
                } else {
                    print EscapeHtml($0);
                }
                SafeGetline(manual);
            }
            print "    </li>";
            print "  </ul>";

        } else if ($0 == "") {
            if (inP) {
                print "  </p>";
                inP = 0;
            }

        } else {
            if (!inP) {
                inP = 1;
                print "  <p>";
            }
            print EscapeHtml($0);
        }
    }
    if (inP) {
        print "  </p>";
        inP = 0;
    }

    SafeGetline(history);
    print "  <h1 id=\"" GetId($0) "\">" EscapeHtml($0) "</h1>";

    while (getline < history) {
        if (match($0, /^ {7}([^ ].*)$/, line)) {
            print "  <h3>" EscapeHtml(line[1]) "</h3>";

        } else if ($0 != "") {
            print "  <pre>" EscapeHtml($0);
            SafeGetline(history);
            while ($0 != "") {
                print EscapeHtml($0);
                SafeGetline(history);
            }
            print "</pre>";
        }
    }

    while (getline < template) print;
}
