#include "f204_sample_in_ball_65/sample_in_ball_host.hpp"
#include "sha3.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <fstream>
#include <string>
#include <sstream>

namespace {
int g_fails=0;
void expect(bool ok,const char*m){if(!ok){std::fprintf(stderr,"FAIL:%s\n",m);++g_fails;}}
void shake_sq(void*, const uint8_t seed[f204_sample_in_ball_65::kCtildeBytes], size_t offset, uint8_t*out, size_t outlen){
  sha3_ctx_t c; shake256_init(&c); shake_update(&c,seed,f204_sample_in_ball_65::kCtildeBytes); shake_xof(&c);
  std::vector<uint8_t> sink(offset+outlen); shake_out(&c,sink.data(),offset+outlen);
  std::memcpy(out,sink.data()+offset,outlen);
}
} // namespace
int main(int argc,char**argv){
  expect(f204_sample_in_ball_65::kTau==49,"tau");
  expect(f204_sample_in_ball_65::kCtildeBytes==48,"ctilde");
  // vectors from python if provided
  const char* vec = argc>=2?argv[1]:"vectors_sib_65.txt";
  FILE*f=std::fopen(vec,"r");
  if(!f){std::fprintf(stderr,"FAIL open %s\n",vec);return 2;}
  char line[8192];
  int nvec=0;
  while(std::fgets(line,sizeof(line),f)){
    if(std::strncmp(line,"SEED ",5)!=0) continue;
    uint8_t seed[48];
    for(int i=0;i<48;i++){unsigned v; if(std::sscanf(line+5+2*i,"%2x",&v)!=1){expect(false,"seed");break;} seed[i]=(uint8_t)v;}
    if(!std::fgets(line,sizeof(line),f)){expect(false,"poly");break;}
    int32_t expect_c[256], got[256];
    char*p=line; int n=0;
    for(int i=0;i<256;i++){int v; if(std::sscanf(p," %d%n",&v,&n)!=1){expect(false,"parse");break;} expect_c[i]=v; p+=n;}
    f204_sample_in_ball_65::sample_in_ball(got,seed,shake_sq,nullptr);
    expect(f204_sample_in_ball_65::is_valid_challenge(got,256,49),"valid");
    expect(std::memcmp(got,expect_c,sizeof(got))==0,"match");
    ++nvec;
    if(g_fails) break;
  }
  std::fclose(f);
  expect(nvec>=10,"nvec");
  if(g_fails){std::fprintf(stderr,"fails %d\n",g_fails);return 1;}
  std::printf("probe-f204-aiv-ntt-sample-in-ball-65: PASS (%d vectors · τ=49)\n",nvec);
  return 0;
}
