// Clan IDs: Tha Roon=0, Obblinox=1, Eaggra=2, Shama Li=3.
static bool RoadOwnerAllowed(int owner){
 if(owner<1||owner>8)return false;
 int race=*(U8*)(0x544122+(owner-1)*257);return race==1||race==2;
}
static bool RoadOrderAllowed(int id,int command){
 if(id<=0||id>=2048||Thing(id)[1]!=2||!RoadOwnerAllowed(Thing(id)[24]))return false;
 // Paved Roads (0x4D) belong only to Eaggra workers and their specialist Artisan.
 if(command==0x4d)return Thing(id)[24]>=1&&Thing(id)[24]<=8&&*(U8*)(0x544122+(Thing(id)[24]-1)*257)==2&&(Thing(id)[0]==33||Thing(id)[0]==34);
 return command==0x4e;
}
