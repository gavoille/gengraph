#include "../common.h"


int main(int argc, char * argv[])
{
  InitTest("-output");
  // ChangeMainSeed(0ul);


  fixed_str filename;

  // on teste juste que les écritures de graphes ne causent pas de plantage

  filename = ChangeFilename(argv[0], "graph-output.gg");
  Run("random", "30", ".3", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.list");
  Run("ring", "50", "8", "5", "9", ".", "-fast", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.mat");
  Run("random", "30", ".3", "-directed", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.smat");
  Run("random", "30", ".3", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output-vertex.txt");
  Run("grid", "5", "5", "5", ".",
    "-format", "vertex", "124", "-output", filename.s, "-format", "auto");

  filename = ChangeFilename(argv[0], "graph-output.pos");
  Run("gabriel", "80", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.gv");
  Run("random", "30", ".3", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.html");
  Run("random", "30", ".3", "-directed", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.tex");
  Run("gabriel", "80", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.pdf");
  Run("random", "30", ".3", "-output", filename.s);

  filename = ChangeFilename(argv[0], "graph-output.png");
  Run("random", "30", ".3", "-output", filename.s);
}
