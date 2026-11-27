net n
{
 node A
 {
  TYPE = CPT;
  HEADER = { ID = A; NAME = "A"; };
  PARENTS = ();
  DEFINITION =
  {
   NAMESTATES = (a0);
   PROBABILITIES = (1.0);
  };
 };
 node B
 {
  TYPE = CPT;
  HEADER = { ID = B; NAME = "B"; };
  PARENTS = (A);
  DEFINITION =
  {
   NAMESTATES = (b0, b1);
   PROBABILITIES = (0.3, 0.7);
  };
 };
};
