#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/query.h>
#include <gengraph/graph.h>

void OutVrmlInit(FILE * file, query * Q, int d[Q->n])
{
    if (Q->xy == NULL) {
        FatalError(GGERR_INVALID_PARAMETER, "VRML nécessite un graphe géométrique (utilisez -xy)");
    }

    fprintf(file, "#VRML V2.0 utf8\n");
    fprintf(file, "Transform {\n");
    fprintf(file, "  children [\n");

    // Couleurs des sommets
    color_data colData = {0};  // initialisation sécurisée
    if (d != NULL) {
        colData = GetColorData(Q, d);
    }
    color defaultColor = {255, 255, 255};

    for (int i = 0; i < Q->n; ++i) {
        double x = Q->xy->pos[i].x;
        double y = Q->xy->pos[i].y;
        double z = Q->xy->pos[i].z;

        color c = defaultColor;
        if (colData.nb > 0) {
            c = colData.colors[colData.vColIndices[i]];
        }

        fprintf(file, "    Transform {\n");
        fprintf(file, "      translation %.6f %.6f %.6f\n", x, y, z);
        fprintf(file, "      children [\n");
        fprintf(file, "        Shape {\n");
        fprintf(file, "          geometry Sphere { radius 0.02 }\n");
        fprintf(file, "          appearance Appearance {\n");
        fprintf(file, "            material Material { diffuseColor %.3f %.3f %.3f }\n",
                c.r / 255.0, c.g / 255.0, c.b / 255.0);
        fprintf(file, "          }\n");
        fprintf(file, "        }\n");
        fprintf(file, "      ]\n");
        fprintf(file, "    }\n");
    }

    if (colData.nb > 0) {
        free(colData.colors);
        free(colData.vColIndices);
    }

    // Début de l'IndexedLineSet pour les arêtes
    fprintf(file, "    Shape {\n");
    fprintf(file, "      geometry IndexedLineSet {\n");
    fprintf(file, "        coord Coordinate {\n");
    fprintf(file, "          point [\n");
    for (int i = 0; i < Q->n; ++i) {
        fprintf(file, "            %.6f %.6f %.6f,\n",
                Q->xy->pos[i].x, Q->xy->pos[i].y, Q->xy->pos[i].z);
    }
    fprintf(file, "          ]\n");
    fprintf(file, "        }\n");
    fprintf(file, "        coordIndex [\n");
}

void OutVrmlEdges(FILE * file, query * Q)
{
    query_edge_data data = {};
    QueryReinit(Q, &data);
    while (QueryEdge(Q, &data)) {
        fprintf(file, "          %d, %d, -1,\n", Q->i, Q->j);
    }
}

void OutVrmlEnd(FILE * file, query * Q, int d[Q->n])
{
    (void)Q; (void)d;
    fprintf(file, "        ]\n");
    fprintf(file, "      }\n");
    fprintf(file, "    }\n");
    fprintf(file, "  ]\n");
    fprintf(file, "}\n");
}