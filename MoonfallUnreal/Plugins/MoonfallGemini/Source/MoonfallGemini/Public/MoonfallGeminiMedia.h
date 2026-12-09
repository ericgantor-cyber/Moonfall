#pragma once
#include <cstdint>
namespace MoonfallGeminiMedia {
 constexpr unsigned MaxSeconds=12;
 constexpr unsigned MaxPcmBytes=384000;
 constexpr unsigned WavHeaderBytes=44;
 constexpr bool ValidPcm(unsigned Rate,unsigned Channels,unsigned Bits,unsigned Bytes){
  return Rate==16000&&Channels==1&&Bits==16&&Bytes>=3200&&Bytes<=MaxPcmBytes&&Bytes%2==0;
 }
 inline void Write16(std::uint8_t* Out,unsigned N){Out[0]=N&255;Out[1]=(N>>8)&255;}
 inline void Write32(std::uint8_t* Out,unsigned N){Write16(Out,N);Write16(Out+2,N>>16);}
 inline bool Header(std::uint8_t (&Out)[WavHeaderBytes],unsigned Bytes){
  if(!ValidPcm(16000,1,16,Bytes))return false;
  const char* R="RIFF";const char* W="WAVEfmt ";const char* D="data";
  for(unsigned I=0;I<4;++I){Out[I]=R[I];Out[36+I]=D[I];}
  for(unsigned I=0;I<8;++I)Out[8+I]=W[I];
  Write32(Out+4,36+Bytes);Write32(Out+16,16);Write16(Out+20,1);
  Write16(Out+22,1);Write32(Out+24,16000);Write32(Out+28,32000);
  Write16(Out+32,2);Write16(Out+34,16);Write32(Out+40,Bytes);return true;
 }
}
