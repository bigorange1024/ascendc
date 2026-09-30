#include "f204_expand_a_65/expand_a_host.hpp"
extern "C" {
#include "sha3.h"
#include "params.h"
#include "poly.h"
}
#undef poly_uniform
extern "C" {
void pqcrystals_ml_dsa_65_host_poly_uniform(poly *a, const uint8_t seed[SEEDBYTES], uint16_t nonce);
}
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
int g_fails=0;
static void expect(bool ok,const char*m){if(!ok){std::fprintf(stderr,"FAIL:%s\n",m);++g_fails;}}
static void shake128_squeeze_at(void*,const uint8_t seed[f204_expand_a_65::kSeedBytes],uint16_t nonce,size_t offset,uint8_t*out,size_t outlen){
  sha3_ctx_t c; shake128_init(&c); shake_update(&c,seed,f204_expand_a_65::kSeedBytes);
  uint8_t t[2]={uint8_t(nonce&0xff),uint8_t((nonce>>8)&0xff)}; shake_update(&c,t,2); shake_xof(&c);
  std::vector<uint8_t> sink(offset+outlen); shake_out(&c,sink.data(),offset+outlen); memcpy(out,sink.data()+offset,outlen);
}
int main(){
  expect(K==6&&L==5&&f204_expand_a_65::kK==6&&f204_expand_a_65::kL==5,"KL");
  uint8_t rho[32]; for(int i=0;i<32;i++) rho[i]=uint8_t((i*19+5)&0xFF);
  for(int i=0;i<6;i++) for(int j=0;j<5;j++){
    uint16_t nonce=uint16_t((i<<8)+j);
    int32_t ours[256]; poly vend{};
    f204_expand_a_65::poly_uniform(ours,rho,nonce,shake128_squeeze_at,nullptr);
    pqcrystals_ml_dsa_65_host_poly_uniform(&vend,rho,nonce);
    expect(memcmp(ours,vend.coeffs,sizeof(ours))==0,"uniform");
    expect(f204_expand_a_65::coeffs_in_q(ours,256),"inQ");
  }
  int32_t mat[6][5][256];
  f204_expand_a_65::expand_a(mat,rho,shake128_squeeze_at,nullptr);
  if(g_fails){fprintf(stderr,"fails %d\n",g_fails);return 1;}
  puts("probe-f204-aiv-ntt-expand-a-65: PASS ((6,5) vs vendor)");
  return 0;
}
