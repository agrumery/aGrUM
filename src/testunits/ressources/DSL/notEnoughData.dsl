net n
{
 node A
 {
  TYPE = CPT;
  HEADER = { ID = A; NAME = "A"; };
  PARENTS = ();
  DEFINITION =
  {
   NAMESTATES = (a0, a1);
   PROBABILITIES = (0.2, 0.8);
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
