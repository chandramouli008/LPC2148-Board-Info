
void delayUS(unsigned int dlyUS)
{
	dlyUS*=12;
	while(dlyUS--);
}
void delayMS(unsigned int dlyMS)
{
		dlyMS*=12000;
	  while(dlyMS--);

}
void delayS(unsigned int dlyS)
{
		dlyS*=12000000;
	  while(dlyS--);
}

int main()
{
	delayUS(1);
	delayMS(1);
	delayS(1);
	while(1);	
}
