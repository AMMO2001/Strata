#include <strata/strata.hpp>
#include <iostream>
int main(){
 strata::Table t("Precision");
 t.add_column("x",strata::StorageFloat{1e30,1.,-1e30});
 std::cout.precision(17);
 std::cout<<t.sum("x")<<" "<<t.mean("x")<<"\n";
 return !(t.sum("x")==1 && t.mean("x")==1./3);
}
