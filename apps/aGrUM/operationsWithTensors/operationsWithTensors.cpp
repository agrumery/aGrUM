#include <iostream>

#include <agrum/base/variables/rangeVariable.h>
#include <agrum/base/multidim/tensor.h>

void simpleTensors() {
  auto a=gum::RangeVariable("a", "afoo", 2);
  auto b=gum::RangeVariable("b", "bfoo", 2);
  auto c=gum::RangeVariable("c", "cfoo", 2);
  
  gum::Tensor<double> p1;
  p1<<a<<b;  
  p1.fillWith({0.1,0.2,0.3,0.4});
  
  gum::Tensor<double> p2;
  p2<<b<<c;  
  p2.fillWith({0.3,0.4,0.1,0.2});

  std::cout<<"p1: "<<p1<<std::endl;
  std::cout<<"p2: "<<p2<<std::endl;
  
  std::cout<<"p1*p2: "<<p1*p2<<std::endl;  
  std::cout<<"p1+p2: "<<p1+p2<<std::endl;  
  std::cout<<"p1/p2: "<<p1/p2<<std::endl;  
  std::cout<<"p1-p2: "<<p1-p2<<std::endl;  
  
}


int main(void) {
  simpleTensors();
}
