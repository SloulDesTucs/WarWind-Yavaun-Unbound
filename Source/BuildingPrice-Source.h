// Construction tooltips use the same live definition prices as native spending.
static const char* BuildingPriceText(U32 key){
 int definition=-1;const char*prefix=0;switch(key){
 case 0x8000001eu:definition=3;prefix="Academy (<W>ar college)  ";break;
 case 0x8000001fu:definition=4;prefix="Laboratory (<T>ech facility)  ";break;
 case 0x80000020u:definition=5;prefix="University (<A>rcanery)  ";break;
 case 0x80000069u:definition=9;prefix="Military Base (<W>ar College)  ";break;
 case 0x8000006au:definition=10;prefix="Garage (<T>ech Facility)  ";break;
 case 0x8000006bu:definition=11;prefix="Cathedral (<A>rcanery)  ";break;
 case 0x800000b4u:definition=15;prefix="Garrison (<W>ar College)  ";break;
 case 0x800000b5u:definition=16;prefix="Plant (<T>ech Facility)  ";break;
 case 0x800000b6u:definition=17;prefix="Conservatory (<A>rcanery)  ";break;
 case 0x800000ffu:definition=21;prefix="Outpost (<W>ar College)  ";break;
 case 0x80000100u:definition=22;prefix="Guild House (<T>ech Facility)  ";break;
 case 0x80000101u:definition=23;prefix="Temple (<A>rcanery)  ";break;
 default:return 0;}
 static char text[96];int n=0;while(prefix[n]){text[n]=prefix[n];++n;}
 unsigned cost=*(U16*)(0x4b5e4c+definition*24+14);char digits[10];int d=0;do{digits[d++]=(char)('0'+cost%10);cost/=10;}while(cost);
 while(d)text[n++]=digits[--d];text[n++]='R';text[n]=0;return text;
}
