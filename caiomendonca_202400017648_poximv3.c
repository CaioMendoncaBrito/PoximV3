#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
//quando enviei mudei o lbu que estava com sem o offset no print isso resolveu
//div sem r2!=0 ok 
//arrumar o rem dando -1 ok
//ajeitei os prints do slti e do sltiu; andi para 03x
//0x800004cc:lbu    t0,0x12b(gp)        t0=mem[0x8000080f]=0x000000aa


//#cache_mem:dwm0x800016e1line=6,valid={1,1},age={25,22},id={0x1000030,0x10000ff}
int main(int argc, char* argv[]) {
	// Outputting separator
	////printf("--------------------------------------------------------------------------------\n");
	// Iterating over arguments
	/*
	for(uint32_t i = 0; i < argc; i++) {
		// Outputting argument
		//printf("argv[%i] = %s\n", i, argv[i]);
	}*/
	// Opening input and output files using proper permissions
	//"teste.txt"
	//"output.txt"
	//"toutput.txt"
	//"tinput.txt"
	FILE* input = fopen(argv[1], "r");
	FILE* output = fopen(argv[2], "w");
	FILE* terminal_in = fopen(argv[3], "r");  // OPTIONAL
	FILE* terminal_out = fopen(argv[4], "w"); // OPTIONAL
	// Setting memory offset to 0x80000000
	//const uint32_t offset = 0x80000000;
	
	// Creating 32 registers initialized with zero and labels
	uint32_t x[32] = { 0 };
	//o mstatus começa com valor 0x00001800
	uint32_t csr[7] = {};
	//Interrupt status register usado no 100000002
	uint8_t isr=1;
	//Interrupt enable register;
	uint8_t ier=0;
	//PRIORIDADE UART 0x0c000000
	uint32_t priority[32]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	//PENDENTE UART 0x0c001000
	uint32_t pending=0;
	//HABILITADOR UART 0x0c002000
	uint32_t enable=0;
	//TRESHHOLD UART 0x0c200000
	uint32_t treshHold=0;
	uint32_t prioritario=0;
	
	
	const char* x_label[32] = { "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6" };
	const char* csr_label[7] ={"mstatus","mie","mtvec","mepc","mcause","mtval","mip"};
	const char* e_event[5] = {"instruction_fault", "illegal_instruction", "load_fault", "store_fault", "environment_call" };
	const char* i_event[3] = {"software","timer","external" };
	// Creating pc register initialized with memory offset
	// Creating 32 KiB memory for both data and instructions
	uint8_t* mem = (uint8_t*)calloc(32 * 1024, sizeof(uint8_t));
	// Reading memory contents from input hexadecimal file
	// .
	// .
	// .
	// Manually filling memory just for testing purposes
	// 80000000: 100000ef jal    0x80000100
	// ...
	// 80000100: 01f01013 slli   zero,zero,0x1f
	// 80000104: 00100073 ebreak
	// 80000108: 40705013 srai   zero,zero,0x7
	uint32_t offset=0x80000000;
	uint32_t ofset;
	uint32_t temp=0;
	int inicial=0;
	unsigned int hexa;
	
	while(!feof(input)){
		if(fscanf(input, "@%x", &ofset)==1){
			////printf("Aqui:%x\n",ofset);
			if(inicial==0){
				offset =ofset;
			}
			temp=0;
			inicial++;
		}
		else{
			while (fscanf(input, "%x", &hexa) == 1){
				////printf("OI:%x    mem:%x\n",hexa,ofset+temp);
				mem[(ofset+temp)-offset]=(uint8_t)hexa;
				temp++;
			}
		}
	}
	uint32_t pc = offset;

	// Setting run condition
	uint8_t run = 1;
	int i=0;
	int erro=-1;
	int32_t erroL;
	int32_t erroS;
	//int limite =0;
	uint64_t mtime=0;
	uint64_t mtimecmp=0;
	//[linha][0]=valido1,[1]=valido2,[2]=endereçoV1,[3]=endereçoV2,[4]=age1,[5]=age2,[6]=id1,[7]=id2
	uint32_t validsI[8][8];
	uint32_t linhasCacheI[8]={0,0,0,0,0,0,0,0};
	uint32_t validsD[8][8];
	uint32_t linhasCacheD[8]={0,0,0,0,0,0,0,0};
	int hitsI=0;
	int missesI=0;
	int hitsD=0;
	int missesD=0;
	
	for(int i=0; i<8;i++){
		for(int j=0 ;j<8; j++){
			validsI[i][j]=0;
			validsD[i][j]=0;
		}
	}
	uint32_t blocksI[8][2][4];
	uint32_t blocksD[8][2][4];
	for(int i=0; i<8;i++){
		for(int j=0 ;j<2; j++){
			for(int k=0; k<4 ;k++){
				blocksI[i][j][k]=0;
				blocksD[i][j][k]=0;
			}
		}
	}
	void cacheI(uint32_t validos[8][8] , uint32_t linhas[8] , uint32_t blocos[8][2][4] , uint32_t pcAux, int ex){
		int line=0;
		int printaHit=0;
		uint32_t id=pcAux>>7;
		uint32_t pcCache=(pcAux<<24)>>24; 
		uint32_t prePc = (pcAux>>8)<<8;
		if((pcCache>=0x00 && pcCache<0x10) || (pcCache>=0x80 && pcCache<0x90)){line=0; 
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x00 && pcCache<0x10)){linhas[0]=prePc | 0x00;}
				else{linhas[0]=prePc | 0x80;} 
			}  
			else{
				if((pcCache>=0x00 && pcCache<0x10)){linhas[0]=prePc | 0x00;}
				else{linhas[0]=prePc | 0x80;} 
				printaHit=0;}}
		
		else if((pcCache>=0x10 && pcCache<0x20) || (pcCache>=0x90 && pcCache<0xa0)){line=1;  
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x10 && pcCache<0x20)){linhas[1]=prePc | 0x10;} 
				else{linhas[1]=prePc | 0x90;}
			}  
			else{
				if((pcCache>=0x10 && pcCache<0x20)){linhas[1]=prePc | 0x10;} 
				else{linhas[1]=prePc | 0x90;}
				printaHit=0;}}
				
		else if((pcCache>=0x20 && pcCache<0x30) || (pcCache>=0xa0 && pcCache<0xb0)){line=2;
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x20 && pcCache<0x30)){linhas[2]=prePc | 0x20;} 
				else{linhas[2]=prePc | 0xa0;}
			}  
			else{
				if((pcCache>=0x20 && pcCache<0x30)){linhas[2]=prePc | 0x20;} 
				else{linhas[2]=prePc | 0xa0;}
				printaHit=0;}}
			
		else if((pcCache>=0x30 && pcCache<0x40) || (pcCache>=0xb0 && pcCache<0xc0)){line=3; 
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x30 && pcCache<0x40)){linhas[3]=prePc | 0x30;}  
				else{linhas[3]=prePc | 0xb0;}
			}  
			else{
				if((pcCache>=0x30 && pcCache<0x40)){linhas[3]=prePc | 0x30;}  
				else{linhas[3]=prePc | 0xb0;}
				printaHit=0;}}
		
		else if((pcCache>=0x40 && pcCache<0x50) || (pcCache>=0xc0 && pcCache<0xd0)){line=4; 
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x40 && pcCache<0x50)){linhas[4]=prePc | 0x40;} 
				else{linhas[4]=prePc | 0xc0;}
			}  
			else{
				if((pcCache>=0x40 && pcCache<0x50)){linhas[4]=prePc | 0x40;} 
				else{linhas[4]=prePc | 0xc0;}
				printaHit=0;}}
		
		else if((pcCache>=0x50 && pcCache<0x60) || (pcCache>=0xd0 && pcCache<0xe0)){line=5;
			 if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				 if((pcCache>=0x50 && pcCache<0x60)){linhas[5]=prePc | 0x50;}
				 else{linhas[5]=prePc | 0xd0;}  
			 }  
			 else{
				 if((pcCache>=0x50 && pcCache<0x60)){linhas[5]=prePc | 0x50;}
				 else{linhas[5]=prePc | 0xd0;} 
				 printaHit=0;}}
		
		else if((pcCache>=0x60 && pcCache<0x70) || (pcCache>=0xe0 && pcCache<0xf0)){line=6; 
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x60 && pcCache<0x70)){linhas[6]=prePc | 0x60;}
				else{linhas[6]=prePc | 0xe0;}
			}  
			else{
				if((pcCache>=0x60 && pcCache<0x70)){linhas[6]=prePc | 0x60;}
				else{linhas[6]=prePc | 0xe0;}
				printaHit=0;}}
		
		else if((pcCache>=0x70 && pcCache<0x80) || (pcCache>=0xf0 && pcCache<=0xff)){line=7; 
			if((pcAux>=validos[line][2] && pcAux<=validos[line][2]+12) || (pcAux>=validos[line][3] && pcAux<=validos[line][3]+12)){printaHit=1;
				if((pcCache>=0x70 && pcCache<0x80)){linhas[7]=prePc | 0x70;}
				else{linhas[7]=prePc | 0xf0;} 
			}  
			else{
				if((pcCache>=0x70 && pcCache<0x80)){linhas[7]=prePc | 0x70;}
				else{linhas[7]=prePc | 0xf0;} 
				printaHit=0;}}
		
		if(printaHit==0){
			for(int i =0 ; i<8 ;i++){
				if(validos[i][0]!=0){
					if(validos[i][4]<255){
						validos[i][4]++;
					}
				}
				if(validos[i][1]!=0){
					if(validos[i][5]<255){
						validos[i][5]++;
					}
				}
			}
			missesI++;
			fprintf(output,"#cache_mem:irm    0x%08x        line=%d,valid={%d,%d},age={%d,%d},id={0x%07x,0x%07x}\n",pcAux,line,validos[line][0],validos[line][1],validos[line][4],validos[line][5],validos[line][6],validos[line][7]);
			if(validos[line][0]==0 && ex!=1){
				validos[line][0]=1;
				validos[line][2]=linhas[line];
				validos[line][6]=id;
				uint32_t pcAux2=linhas[line];
				for(int k=0; k<4;k++){
					const uint32_t instruction = ((uint32_t*)(mem))[(pcAux2 - offset) >> 2];
					blocos[line][0][k]=instruction;
					pcAux2=pcAux2+4;
				}
			}
			else if(validos[line][1]==0 && ex!=1){
				validos[line][1]=1;
				validos[line][3]=linhas[line];
				validos[line][7]=id;
				uint32_t pcAux2=linhas[line];
				for(int k=0; k<4;k++){
					const uint32_t instruction = ((uint32_t*)(mem))[(pcAux2 - offset) >> 2];
					blocos[line][1][k]=instruction;
					pcAux2=pcAux2+4;
				}
			}
			else{
				int escolha=0;
				if(validos[line][4]>=validos[line][5] && ex!=1){
					validos[line][0]=1;
					validos[line][2]=linhas[line];
					validos[line][6]=id;
					validos[line][4]=0;
				}
				else if(validos[line][5]>=validos[line][4] && ex!=1){
					escolha=1;
					validos[line][1]=1;
					validos[line][3]=linhas[line];
					validos[line][7]=id;
					validos[line][5]=0;
				}
				if(ex!=1){
					uint32_t pcAux2=linhas[line];
					for(int k=0; k<4;k++){
						const uint32_t instruction = ((uint32_t*)(mem))[(pcAux2 - offset) >> 2];
						blocos[line][escolha][k]=instruction;
						pcAux2=pcAux2+4;
					}
				}
				
			}
		}
		if(printaHit==1){
			for(int i =0 ; i<8 ;i++){
				if(validos[i][0]!=0){
					if(validos[i][4]<255){
						validos[i][4]++;
					}
				}
				if(validos[i][1]!=0){
					if(validos[i][5]<255){
						validos[i][5]++;
					}
				}
			}
			
			
			int pickId=0;
			int pickBlock=0;
			if(linhas[line]==validos[line][2]){
				pickId=6;
				pickBlock=0;
			}
			else{
				pickId=7;
				pickBlock=1;
			}
			validos[line][pickBlock+4]=0;
			hitsI++;
			fprintf(output,"#cache_mem:irh    0x%08x        line=%d,age=0,id=0x%06x,block[%d]={0x%08x,0x%08x,0x%08x,0x%08x}\n",pcAux,line,validos[line][pickId],pickBlock,blocos[line][pickBlock][0],blocos[line][pickBlock][1],blocos[line][pickBlock][2],blocos[line][pickBlock][3]);
		}
}
	
	void cacheD(uint32_t validos[8][8] , uint32_t linhas[8] , uint32_t blocos[8][2][4] , uint32_t adress, int r_w ,int ex,uint32_t escrita, int b_h_full){
		//fprintf(output,"0x%08x   AH",mem[0x800016f0 - offset]);
		int line=0;
		int printaHit=0;
		uint32_t id=(adress+offset)>>7;
		uint32_t pcCache=(adress<<24)>>24; 
		uint32_t prePc = (adress>>8)<<8;
		
		
		if((pcCache>=0x00 && pcCache<0x10) || (pcCache>=0x80 && pcCache<0x90)){line=0; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x00 && pcCache<0x10)){linhas[0]=prePc | 0x00;}
				else{linhas[0]=prePc | 0x80;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x00 && pcCache<0x10)){linhas[0]=prePc | 0x00;}
					else{linhas[0]=prePc | 0x80;}
				}
				printaHit=0;}}
		
		else if((pcCache>=0x10 && pcCache<0x20) || (pcCache>=0x90 && pcCache<0xa0)){line=1;  
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x10 && pcCache<0x20)){linhas[1]=prePc | 0x10;} 
				else{linhas[1]=prePc | 0x90;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x10 && pcCache<0x20)){linhas[1]=prePc | 0x10;} 
					else{linhas[1]=prePc | 0x90;}
				}
				printaHit=0;}}
				
		else if((pcCache>=0x20 && pcCache<0x30) || (pcCache>=0xa0 && pcCache<0xb0)){line=2; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x20 && pcCache<0x30)){linhas[2]=prePc | 0x20;} 
				else{linhas[2]=prePc | 0xa0;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x20 && pcCache<0x30)){linhas[2]=prePc | 0x20;} 
					else{linhas[2]=prePc | 0xa0;}
				}
				printaHit=0;}}
			
		else if((pcCache>=0x30 && pcCache<0x40) || (pcCache>=0xb0 && pcCache<0xc0)){line=3; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x30 && pcCache<0x40)){linhas[3]=prePc | 0x30;}  
				else{linhas[3]=prePc | 0xb0;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x30 && pcCache<0x40)){linhas[3]=prePc | 0x30;}  
					else{linhas[3]=prePc | 0xb0;}
				}
				printaHit=0;}}
		
		else if((pcCache>=0x40 && pcCache<0x50) || (pcCache>=0xc0 && pcCache<0xd0)){line=4; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x40 && pcCache<0x50)){linhas[4]=prePc | 0x40;} 
				else{linhas[4]=prePc | 0xc0;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x40 && pcCache<0x50)){linhas[4]=prePc | 0x40;} 
					else{linhas[4]=prePc | 0xc0;}
				}
				printaHit=0;}}
		
		else if((pcCache>=0x50 && pcCache<0x60) || (pcCache>=0xd0 && pcCache<0xe0)){line=5;
			 if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x50 && pcCache<0x60)){linhas[5]=prePc | 0x50;}
				else{linhas[5]=prePc | 0xd0;} 
			 }  
			 else{
				 if(r_w==1){
					if((pcCache>=0x50 && pcCache<0x60)){linhas[5]=prePc | 0x50;}
					else{linhas[5]=prePc | 0xd0;}
				 } 
				 printaHit=0;}}
		
		else if((pcCache>=0x60 && pcCache<0x70) || (pcCache>=0xe0 && pcCache<0xf0)){line=6; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x60 && pcCache<0x70)){linhas[6]=prePc | 0x60;}
				else{linhas[6]=prePc | 0xe0;}
			}  
			else{
				if((pcCache>=0x60 && pcCache<0x70)){linhas[6]=prePc | 0x60;}
				else{linhas[6]=prePc | 0xe0;}
				printaHit=0;}}
		
		else if((pcCache>=0x70 && pcCache<0x80) || (pcCache>=0xf0 && pcCache<=0xff)){line=7; 
			if(((adress>=validos[line][2] && adress<=validos[line][2]+15) || (adress>=validos[line][3] && adress<=validos[line][3]+15))){printaHit=1;
				if((pcCache>=0x70 && pcCache<0x80)){linhas[7]=prePc | 0x70;}
				else{linhas[7]=prePc | 0xf0;}
			}  
			else{
				if(r_w==1){
					if((pcCache>=0x70 && pcCache<0x80)){linhas[7]=prePc | 0x70;}
					else{linhas[7]=prePc | 0xf0;}
				} 
				printaHit=0;}}
		
		if(printaHit==0 && r_w==1){
			for(int i =0 ; i<8 ;i++){
				if(validos[i][0]!=0){
					if(validos[i][4]<255){
						validos[i][4]++;
					}
				}
				if(validos[i][1]!=0){
					if(validos[i][5]<255){
						validos[i][5]++;
					}
				}
			}
			missesD++;
			//fprintf(output,"Ad 0x%08x v1 0x%08x    v2  0x%08x  OI",   adress  ,validos[line][2], validos[line][3]+12);
			fprintf(output,"#cache_mem:drm    0x%08x        line=%d,valid={%d,%d},age={%d,%d},id={0x%07x,0x%07x}\n",adress +offset,line,validos[line][0],validos[line][1],validos[line][4],validos[line][5],validos[line][6],validos[line][7]);
			if(validos[line][0]==0 && ex!=1){
				validos[line][0]=1;
				validos[line][2]=linhas[line];
				validos[line][6]=id;
				uint32_t adress2=linhas[line];
				for(int k=0; k<4;k++){
					uint32_t data;
					data= (int32_t)(mem[adress2]|(mem[adress2+1] << 8) |(mem[adress2+2] << 16) |(mem[adress2+3] << 24));
					blocos[line][0][k]=data;
					adress2=adress2+4;
				}
			}
			else if(validos[line][1]==0 && ex!=1){
				validos[line][1]=1;
				validos[line][3]=linhas[line];
				validos[line][7]=id;
				uint32_t adress2=linhas[line];
				for(int k=0; k<4;k++){
					uint32_t data;
					data= (int32_t)(mem[adress2]|(mem[adress2+1] << 8) |(mem[adress2+2] << 16) |(mem[adress2+3] << 24));
					blocos[line][1][k]=data;
					adress2=adress2+4;
				}
			}
			else{
				int escolha=0;
				if(validos[line][4]>=validos[line][5] && ex!=1){
					validos[line][0]=1;
					validos[line][2]=linhas[line];
					validos[line][6]=id;
					validos[line][4]=0;
				}
				else if(validos[line][5]>=validos[line][4] && ex!=1){
					escolha=1;
					validos[line][1]=1;
					validos[line][3]=linhas[line];
					validos[line][7]=id;
					validos[line][5]=0;
				}
				if(ex!=1){
					uint32_t adress2=linhas[line];
					for(int k=0; k<4;k++){
						uint32_t data;
						data= (int32_t)(mem[adress2]|(mem[adress2+1] << 8) |(mem[adress2+2] << 16) |(mem[adress2+3] << 24));
						blocos[line][escolha][k]=data;
						adress2=adress2+4;
					}
				}
			}
		}
		if(printaHit==0 && r_w==2){
			for(int i =0 ; i<8 ;i++){
				if(validos[i][0]!=0){
					if(validos[i][4]<255){
						validos[i][4]++;
					}
				}
				if(validos[i][1]!=0){
					if(validos[i][5]<255){
						validos[i][5]++;
					}
				}
			}
			missesD++;
			//fprintf(output,"Ad 0x%08x v1 0x%08x    v2  0x%08x  OI",   adress  ,validos[line][2], validos[line][3]+12);
			fprintf(output,"#cache_mem:dwm    0x%08x        line=%d,valid={%d,%d},age={%d,%d},id={0x%07x,0x%07x}\n",adress+offset,line,validos[line][0],validos[line][1],validos[line][4],validos[line][5],validos[line][6],validos[line][7]);
		}
		if(printaHit==1){
			
			
			for(int i =0 ; i<8 ;i++){
				if(validos[i][0]!=0){
					if(validos[i][4]<255){
						validos[i][4]++;
					}
				}
				if(validos[i][1]!=0){
					if(validos[i][5]<255){
						validos[i][5]++;
					}
				}
			}
			
			
			int pickId=0;
			int pickBlock=0;
			if(linhas[line]==validos[line][2]){
				pickId=6;
				pickBlock=0;
			}
			else{
				pickId=7;
				pickBlock=1;
			}
			
			if(r_w==2 && ex!=1){
				int num = (pcCache & 0xF)/4;
				uint32_t data=0;
				uint32_t data2=0;
				const uint32_t dataAnterior=blocos[line][pickBlock][num];
				const uint32_t dataAnteriorProx=blocos[line][pickBlock][num+1];
				uint32_t dataAnt1= dataAnterior & 0xFF;
				uint32_t dataAnt2= (dataAnterior>>8) & 0xFF;
				uint32_t dataAnt3= (dataAnterior>>16) & 0xFF;
				uint32_t dataAnt4= (dataAnterior>>24) & 0xFF;
				uint32_t dataAnt1Prox= dataAnteriorProx & 0xFF;
				uint32_t dataAnt2Prox= (dataAnteriorProx>>8) & 0xFF;
				uint32_t dataAnt3Prox= (dataAnteriorProx>>16) & 0xFF;
				uint32_t dataAnt4Prox= (dataAnteriorProx>>24) & 0xFF;
				if(b_h_full==1){
					if((adress & 0xF)==0x0 || ((adress & 0xF)==0x4) || ((adress & 0xF)==0x8) || ((adress & 0xF)==0xc)){dataAnt1=escrita & 0xFF;}
					if(((adress & 0xF)==0x1) || ((adress & 0xF)==0x5) || ((adress & 0xF)==0x9) || ((adress & 0xF)==0xd)){dataAnt2=escrita & 0xFF;}
					if(((adress & 0xF)==0x2) || ((adress & 0xF)==0x6) || ((adress & 0xF)==0xa) || ((adress & 0xF)==0xe)){dataAnt3=escrita & 0xFF;}
					if(((adress & 0xF)==0x3) || ((adress & 0xF)==0x7) || ((adress & 0xF)==0xb) || ((adress & 0xF)==0xf)){dataAnt4=escrita & 0xFF;}
					blocos[line][pickBlock][num]=data;
					data= (uint32_t)(dataAnt1 |(dataAnt2 << 8) |(dataAnt3 << 16) |(dataAnt4 << 24));
				}
				if(b_h_full==2){
					if((adress & 0xF)==0x0 || ((adress & 0xF)==0x4) || ((adress & 0xF)==0x8) || ((adress & 0xF)==0xc)){dataAnt1=escrita & 0xFF; dataAnt2=escrita>>8 &0xFF;}
					if(((adress & 0xF)==0x1) || ((adress & 0xF)==0x5) || ((adress & 0xF)==0x9) || ((adress & 0xF)==0xd)){dataAnt2=escrita & 0xFF; dataAnt3=escrita>>8 &0xFF;}
					if(((adress & 0xF)==0x2) || ((adress & 0xF)==0x6) || ((adress & 0xF)==0xa) || ((adress & 0xF)==0xe)){dataAnt3=escrita & 0xFF; dataAnt4=escrita>>8 &0xFF;}
					if(((adress & 0xF)==0x3) || ((adress & 0xF)==0x7) || ((adress & 0xF)==0xb) || ((adress & 0xF)==0xf)){dataAnt4=escrita & 0xFF; dataAnt1Prox=escrita>>8 & 0xFF;}
					data= (uint32_t)(dataAnt1 |(dataAnt2 << 8) |(dataAnt3 << 16) |(dataAnt4 << 24));
					if((adress & 0xF)<0xf){
						data2= (uint32_t)(dataAnt1Prox |(dataAnt2Prox << 8) |(dataAnt3Prox << 16) |(dataAnt4Prox << 24));
						blocos[line][pickBlock][num+1]=data2;
					}
				}
				if(b_h_full==3){
					if((adress & 0xF)==0x0 || ((adress & 0xF)==0x4) || ((adress & 0xF)==0x8) || ((adress & 0xF)==0xc)){dataAnt1=escrita & 0xFF; dataAnt2=escrita>>8 &0xFF; dataAnt3=escrita>>16 &0xFF; dataAnt4=escrita>>24 &0xFF;}
					if(((adress & 0xF)==0x1) || ((adress & 0xF)==0x5) || ((adress & 0xF)==0x9) || ((adress & 0xF)==0xd)){dataAnt2=escrita & 0xFF; dataAnt3=escrita>>8 &0xFF; dataAnt4=escrita>>16 &0xFF; dataAnt1Prox=escrita>>24 &0xFF;}
					if(((adress & 0xF)==0x2) || ((adress & 0xF)==0x6) || ((adress & 0xF)==0xa) || ((adress & 0xF)==0xe)){dataAnt3=escrita & 0xFF; dataAnt4=escrita>>8 &0xFF; dataAnt1Prox=escrita>>16 &0xFF; dataAnt2Prox=escrita>>24 &0xFF;}
					if(((adress & 0xF)==0x3) || ((adress & 0xF)==0x7) || ((adress & 0xF)==0xb) || ((adress & 0xF)==0xf)){dataAnt4=escrita & 0xFF; dataAnt1Prox=escrita>>8 &0xFF; dataAnt2Prox=escrita>>16 &0xFF; dataAnt3Prox=escrita>>24 &0xFF;}
					data= (uint32_t)(dataAnt1 |(dataAnt2 << 8) |(dataAnt3 << 16) |(dataAnt4 << 24));
					if((adress &0xF)<0xd){
						data2= (uint32_t)(dataAnt1Prox |(dataAnt2Prox << 8) |(dataAnt3Prox << 16) |(dataAnt4Prox << 24));
						blocos[line][pickBlock][num+1]=data2;
					}
				}
				blocos[line][pickBlock][num]=data;
			}
			
			
			validos[line][pickBlock+4]=0;
			hitsD++;
			if(r_w==1){
				//fprintf(output,"Ad 0x%08x v1 0x%08x    v2  0x%08x  OI",   adress  ,validos[line][2], validos[line][3]+12);
				fprintf(output,"#cache_mem:drh    0x%08x        line=%d,age=0,id=0x%06x,block[%d]={0x%08x,0x%08x,0x%08x,0x%08x}\n",adress+offset,line,validos[line][pickId],pickBlock,blocos[line][pickBlock][0],blocos[line][pickBlock][1],blocos[line][pickBlock][2],blocos[line][pickBlock][3]);
			}
			if(r_w==2){
				//fprintf(output,"Ad 0x%08x v1 0x%08x    v2  0x%08x  OI",   adress  ,validos[line][2], validos[line][3]+12);
				fprintf(output,"#cache_mem:dwh    0x%08x        line=%d,age=0,id=0x%06x,block[%d]={0x%08x,0x%08x,0x%08x,0x%08x}\n",adress+offset,line,validos[line][pickId],pickBlock,blocos[line][pickBlock][0],blocos[line][pickBlock][1],blocos[line][pickBlock][2],blocos[line][pickBlock][3]);
			}
		}
}
	
	
	
	
	// Loop while condition is true
	while(run) {
		//limite++;
		
		cacheI(validsI, linhasCacheI, blocksI,pc,0);
		
		// Reading instruction from memory (4 byte alignment)
		const uint32_t instruction = ((uint32_t*)(mem))[(pc - offset) >> 2];
		
		
		//((instruction >> 31) << 12) | (((instruction >> 25) & 0b111111) << 5) | (((instruction >> 8) & 0b1111) << 1) | (((instruction >> 7) & 0b1) << 11);
		i++;
		// Retrieving instruction opcode (6:0)
		const uint8_t opcode = instruction & 0b1111111;
		// Retrieving instruction fields
		const uint8_t funct7 = instruction >> 25;
		const uint16_t imm = instruction >> 20;
		const int16_t immS= ((instruction>>25)<<5) | ((instruction >> 7)&0b11111 );
		const uint16_t immB=(((instruction >> 31) << 11) | (((instruction  >> 7)& 0x1)<<10) | (((instruction>>25)& 0x3F)<<4) | (((instruction >>8)& 0xF)));
		const uint8_t uimm = (instruction & (0b11111 << 20)) >> 20;
		const uint8_t rs1 = (instruction & (0b11111 << 15)) >> 15;
		const uint8_t rs2= (instruction & (0b11111 << 20)) >> 20;
		const uint8_t funct3 = (instruction & (0b111 << 12)) >> 12;
		const uint8_t rd = (instruction & (0b11111 << 7)) >> 7;
		const uint32_t imm20 = ((instruction >> 31) << 19) | (((instruction & (0b11111111 << 12)) >> 12) << 11) | (((instruction & (0b1 << 20)) >> 20) << 10) | ((instruction & (0b1111111111 << 21)) >> 21);
		const uint16_t mie= csr[1];
		const uint16_t mip= csr[6];
		uint8_t msie=mie>>3 & 1;
		uint8_t mtie=mie>>7 & 1;
		uint8_t meie=mie>>11 & 1;
		uint8_t msip=mip>>3 & 1;
		uint8_t mtip=mip>>7 & 1;
		uint8_t meip=mip>>11 & 1;
		
		
		
		if(mtime>=mtimecmp){
				csr[6]= msip<<3 | 0b1<<7 | meip<<11;
				mtip=1;
		}
		
		
		
		
		
		
		// Checking instruction opcode
		switch(opcode) {
			//TIPO R
			case 0b0110011:{
				//add adição

				
						
				if(funct3==0b000 && funct7 ==0b0000000){
					//printf("0x%08x:add    %s,%s,%s        %s=0x%08x+0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]+(int32_t)x[rs2]);
					fprintf(output,"0x%08x:add    %s,%s,%s        %s=0x%08x+0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]+(int32_t)x[rs2]);
					if(rd!=0 )x[rd]=(int32_t)x[rs1] + (int32_t)x[rs2];
				}
				//sub subtração
				if(funct3==0b000 && funct7 ==0b0100000){
					//printf("0x%08x:sub    %s,%s,%s        %s=0x%08x-0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]-(int32_t)x[rs2]);
					fprintf(output,"0x%08x:sub    %s,%s,%s        %s=0x%08x-0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]-(int32_t)x[rs2]);
					if(rd!=0 )x[rd]=(int32_t)x[rs1] - (int32_t)x[rs2];
				}
				//mul multiplicação
				if(funct3==0b000 && funct7 == 0b0000001){
					//printf("0x%08x:mul    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]*(int32_t)x[rs2]);
					fprintf(output,"0x%08x:mul    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]*(int32_t)x[rs2]);
					if(rd!=0) x[rd]=(int32_t)x[rs1] * (int32_t)x[rs2];
				}
				//mulh multiplicação com sinal retorna os excedentes
				if(funct3==0b001 && funct7 == 0b0000001){
					int64_t upper = (int64_t)((int32_t)x[rs1]) * (int64_t)((int32_t)x[rs2]);
					uint32_t retorno= (uint32_t)(upper>>32);
					//printf("0x%08x:mulh    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],retorno);
					fprintf(output,"0x%08x:mulh    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],retorno);
					if(rd!=0) x[rd]= retorno;
				}
				//mulhu igual ao mulh mas unsigned
				if(funct3==0b011 && funct7 == 0b0000001){
					uint64_t upper = (uint64_t)x[rs1] * (uint64_t)x[rs2];
					uint32_t retorno= (uint32_t)(upper>>32);
					//printf("0x%08x:mulhu    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc, x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(uint32_t)x[rs1],(uint32_t)x[rs2],retorno);
					fprintf(output,"0x%08x:mulhu    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc, x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(uint32_t)x[rs1],(uint32_t)x[rs2],retorno);
					if(rd!=0) x[rd]= retorno;
				}
				//mulhsu igual ao mulh mas o x[rs1] é signed e o x[rs2] é unsigned
				if(funct3==0b010 && funct7== 0b0000001){
					int64_t upper = (int64_t)((int32_t)x[rs1]) * (int64_t)((uint32_t)x[rs2]);//isso vai dar um extend em uint no rs2 e depois fará como se fosse signed
					uint32_t retorno= (uint32_t)(upper>>32);
					//printf("0x%08x:mulhsu    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],x[rs2],retorno);
					fprintf(output,"0x%08x:mulhsu    %s,%s,%s        %s=0x%08x*0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],x[rs2],retorno);
					if(rd!=0) x[rd]= retorno;
				}
				//div divisão
				if(funct3==0b100 && funct7== 0b0000001){
					if(x[rs2]!=0){
						//printf("0x%08x:div    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]/(int32_t)x[rs2]);
						fprintf(output,"0x%08x:div    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]/(int32_t)x[rs2]);
						if(rd!=0) x[rd]=(int32_t)x[rs1] / (int32_t)x[rs2];
					}
					else{
						//printf("0x%08x:div    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(uint32_t)-1);
						fprintf(output,"0x%08x:div    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(uint32_t)-1);
						if(rd!=0) x[rd]=(uint32_t)-1;
					}
				}
				//divu divisão sem sinal
				if(funct3==0b101 && funct7== 0b0000001){
					if(x[rs2]!=0){
						//printf("0x%08x:divu    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]/(uint32_t)x[rs2]);
						fprintf(output,"0x%08x:divu    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]/(uint32_t)x[rs2]);
						if(rd!=0) x[rd]=(uint32_t)x[rs1] / (uint32_t)x[rs2];
					}
					else{
						//printf("0x%08x:divu    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)-1);
						fprintf(output,"0x%08x:divu    %s,%s,%s        %s=0x%08x/0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)-1);
						if(rd!=0) x[rd]=(uint32_t)-1;
					}
				}
				//rem resto
				if(funct3==0b110 && funct7==0b0000001){
					if(x[rs2]!=0){
						//printf("0x%08x:rem    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]%(int32_t)x[rs2]);
						fprintf(output,"0x%08x:rem    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(int32_t)x[rs1]%(int32_t)x[rs2]);
						if(rd!=0) x[rd]=(int32_t)x[rs1] % (int32_t)x[rs2];
					}
					else{
						//printf("0x%08x:rem    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(uint32_t)x[rs1]);
						fprintf(output,"0x%08x:rem    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(int32_t)x[rs1],(int32_t)x[rs2],(uint32_t)x[rs1]);
						if(rd!=0) x[rd]=(uint32_t)x[rs1];
					}
				}
				//remu resto unsigned
				if(funct3==0b111 && funct7==0b0000001){
					if(x[rs2]!=0){
						//printf("0x%08x:remu    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]%(uint32_t)x[rs2]);
						fprintf(output,"0x%08x:remu    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]%(uint32_t)x[rs2]);
						if(rd!=0) x[rd]=(uint32_t)x[rs1] % (uint32_t)x[rs2];
					}
					else{
						//printf("0x%08x:remu    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]);
						fprintf(output,"0x%08x:remu    %s,%s,%s        %s=0x%08x%%0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(uint32_t)x[rs1],(uint32_t)x[rs2],(uint32_t)x[rs1]);
						if(rd!=0) x[rd]=(uint32_t)x[rs1];
					}
				}
				
				
				//obs shifts nesses baseados no rs2 utiliza-se apenas os 5 bits menos significativos para ir até 32 por isso usa-se a mascara com 0x1F
				//sll Shift logically left deslocamento para a esquerda 
				if(funct3==0b001 && funct7==0b0000000){
					const uint32_t deslocado = x[rs1] << (x[rs2]& 0x1F);
					//printf("0x%08x:sll    %s,%s,%s        %s=0x%08x<<%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],x[rs1],(x[rs2]& 0x1F),deslocado);
					fprintf(output,"0x%08x:sll    %s,%s,%s        %s=0x%08x<<%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],x[rs1],(x[rs2]& 0x1F),deslocado);
					if(rd!=0) x[rd]=deslocado;
				}
				//srl Shift logically right deslocamento para a direita
				if(funct3==0b101 && funct7==0b0000000){
					const uint32_t deslocado = x[rs1] >> (x[rs2]& 0x1F);
					//printf("0x%08x:srl    %s,%s,%s        %s=0x%08x>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],(x[rs2]& 0x1F),deslocado);
					fprintf(output,"0x%08x:srl    %s,%s,%s        %s=0x%08x>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],(x[rs2]& 0x1F),deslocado);
					if(rd!=0) x[rd]=deslocado;
				}
				//slt Set less than menor que com sinal
				if(funct3==0b010 && funct7==0b0000000){
					const uint32_t u1= ((int32_t)x[rs1]<(int32_t)x[rs2])? 1 : 0;
					//printf("0x%08x:slt    %s,%s,%s        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(int32_t)x[rs1],(int32_t)x[rs2],u1);
					fprintf(output,"0x%08x:slt    %s,%s,%s        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(int32_t)x[rs1],(int32_t)x[rs2],u1);
					if(rd!=0) x[rd]=u1;
				}
				//sltu Set less than unsigned menor que sem sinal
				if(funct3==0b011 && funct7==0b0000000){
					const uint32_t u1= (x[rs1]<x[rs2])? 1 : 0;
					//printf("0x%08x:sltu    %s,%s,%s        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],x[rs1],x[rs2],u1);
					fprintf(output,"0x%08x:sltu    %s,%s,%s        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd],x[rs1],x[rs2],u1);
					if(rd!=0) x[rd]=u1;
				}
				//sra Shift rigth Arithimetic shift right com sinal
				if(funct3==0b101 && funct7==0b0100000){
					const int32_t deslocado = (int32_t)x[rs1] >> (x[rs2]& 0x1F);
					//printf("0x%08x:sra    %s,%s,%s        %s=0x%08x>>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(int32_t)x[rs1],x[rs2]& 0x1F,deslocado);
					fprintf(output,"0x%08x:sra    %s,%s,%s        %s=0x%08x>>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,(int32_t)x[rs1],x[rs2]& 0x1F,deslocado);
					if(rd!=0) x[rd]=deslocado;
				}
				//and E
				if(funct3==0b111 && funct7==0b0000000){
					const uint32_t and=x[rs1]&x[rs2];
					//printf("0x%08x:and    %s,%s,%s        %s=0x%08x&0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],and);
					fprintf(output,"0x%08x:and    %s,%s,%s        %s=0x%08x&0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],and);
					if(rd!=0) x[rd]=and;
				}
				//or Ou
				if(funct3==0b110 && funct7==0b0000000){
					const uint32_t or=x[rs1]|x[rs2];
					//printf("0x%08x:or    %s,%s,%s        %s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],or);
					fprintf(output,"0x%08x:or    %s,%s,%s        %s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],or);
					if(rd!=0) x[rd]=or;
				}
				//xor Exclusive Or ou excludente
				if(funct3==0b100 && funct7==0b0000000){
					const uint32_t xor=x[rs1]^x[rs2];
					//printf("0x%08x:xor    %s,%s,%s        %s=0x%08x^0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],xor);
					fprintf(output,"0x%08x:xor    %s,%s,%s        %s=0x%08x^0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],x_label[rs2],x_label[rd] ,x[rs1],x[rs2],xor);
					if(rd!=0) x[rd]=xor;
				}
				
				break;
			}
			
			//TIPO I
			case 0b0010011:{
				//addi adição com imediato
				if(funct3==0b000){
					const int32_t imme= ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					//printf("0x%08x:addi    %s,%s,0x%03x        %s=0x%08x+0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],imm,x_label[rd],(int32_t)x[rs1],imme,(int32_t)x[rs1]+imme);
					fprintf(output,"0x%08x:addi    %s,%s,0x%03x        %s=0x%08x+0x%08x=0x%08x\n",pc ,x_label[rd],x_label[rs1],imm,x_label[rd],(int32_t)x[rs1],imme,(int32_t)x[rs1]+imme);
					if(rd!=0) x[rd]= (int32_t)x[rs1]+imme;
				}
				//slti menor que imediato
				if(funct3==0b010){
					const int32_t imme = ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t u1= ((int32_t)x[rs1]<imme)? 1 : 0;
					//printf("0x%08x:slti    %s,%s,0x%03x        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],(int32_t)x[rs1],imme,u1);
					fprintf(output,"0x%08x:slti    %s,%s,0x%03x        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],(int32_t)x[rs1],imme,u1);
					if(rd!=0) x[rd]= u1;
				}
				//sltiu menor que imediato unsigned
				if(funct3==0b011){
					const uint32_t immu= ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t u1= ((uint32_t)x[rs1]<immu)? 1 : 0;
					//printf("0x%08x:sltiu    %s,%s,0x%03x        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],(uint32_t)x[rs1],immu,u1);
					fprintf(output,"0x%08x:sltiu    %s,%s,0x%03x        %s=(0x%08x<0x%08x)=%d\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],(uint32_t)x[rs1],immu,u1);
					if(rd!=0) x[rd]= u1;
				}
				//xori xor imediato
				if(funct3==0b100){
					const int32_t imme= ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t xori=x[rs1]^imme;
					//printf("0x%08x:xori    %s,%s,0x%03x        %s=0x%08x^0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd] ,x[rs1],imme,xori);
					fprintf(output,"0x%08x:xori    %s,%s,0x%03x        %s=0x%08x^0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd] ,x[rs1],imme,xori);
					if(rd!=0) x[rd]=xori;
				}
				//ori or imediato
				if(funct3==0b110){
					const int32_t imme= ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t ori=x[rs1]|imme;
					//printf("0x%08x:ori    %s,%s,0x%03x        %s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],x[rs1],imme,ori);
					fprintf(output,"0x%08x:ori    %s,%s,0x%03x        %s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd],x[rs1],imme,ori);
					if(rd!=0) x[rd]=ori;
				}
				//andi and imediato
				if(funct3==0b111){
					const int32_t imme= ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t andi=x[rs1]&imme;
					//printf("0x%08x:andi    %s,%s,0x%03x        %s=0x%08x&0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd] ,x[rs1],imme,andi);
					fprintf(output,"0x%08x:andi    %s,%s,0x%03x        %s=0x%08x&0x%08x=0x%08x\n",pc,x_label[rd],x_label[rs1],imm,x_label[rd] ,x[rs1],imme,andi);
					if(rd!=0) x[rd]=andi;
				}
				
				
				//slli sll imediato
				if(funct3 == 0b001 && funct7 == 0b0000000) {
					const uint32_t resultado = x[rs1] << (uimm& 0x1F);
					//printf("0x%08x:slli    %s,%s,%u        %s=0x%08x<<%u=0x%08x\n", pc, x_label[rd], x_label[rs1], uimm, x_label[rd], x[rs1], (uimm& 0x1F), resultado);
					fprintf(output,"0x%08x:slli    %s,%s,%u        %s=0x%08x<<%u=0x%08x\n", pc, x_label[rd], x_label[rs1], uimm, x_label[rd], x[rs1],(uimm& 0x1F), resultado);
					if(rd != 0) x[rd] = resultado;
				}
				//srli srl imediato
				if(funct3 == 0b101 && funct7 == 0b0000000) {
					const uint32_t resultado = x[rs1] >> (uimm& 0x1F);
					//printf("0x%08x:srli    %s,%s,%u        %s=0x%08x>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], uimm, x_label[rd], x[rs1],(uimm& 0x1F), resultado);
					fprintf(output,"0x%08x:srli    %s,%s,%u        %s=0x%08x>>%u=0x%08x\n", pc, x_label[rd], x_label[rs1], uimm, x_label[rd], x[rs1],(uimm& 0x1F), resultado);
					if(rd != 0) x[rd] = resultado;
				}
				//srai sra imediato
				if(funct3 == 0b101 && funct7 == 0b0100000){
					const int32_t deslocado = (int32_t)x[rs1] >> (uimm & 0x1F);
					//printf("0x%08x:srai %s,%s,%u %s=0x%08x>>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],(uimm & 0x1F),x_label[rd] ,(int32_t)x[rs1],(uimm & 0x1F),deslocado);
					fprintf(output,"0x%08x:srai %s,%s,%u %s=0x%08x>>>%u=0x%08x\n",pc,x_label[rd],x_label[rs1],(uimm & 0x1F),x_label[rd] ,(int32_t)x[rs1],(uimm & 0x1F),deslocado);
					if(rd!=0) x[rd]=deslocado;
				}
				break;
			}
			case 0b1100111:{
				//jalr
				if(funct3==0b000){
					const uint32_t imme = ((imm>>11)&1)?(0xFFFFF000 | imm): imm;
					const uint32_t address = x[rs1] + imme;
					//printf("0x%08x:jalr    %s,%s,0x%03x        pc=0x%08x+0x%08x,%s=0x%08x\n", pc, x_label[rd],x_label[rs1] ,imm,x[rs1], imme,x_label[rd], pc + 4);
					fprintf(output,"0x%08x:jalr    %s,%s,0x%03x        pc=0x%08x+0x%08x,%s=0x%08x\n", pc, x_label[rd],x_label[rs1] ,imm,x[rs1], imme,x_label[rd], pc + 4);
					if(rd != 0) x[rd] = pc + 4;
					pc= address-4;
					if(pc+4<offset || pc+4>(offset+(32*1024)) ){
						erro=1;
					}
				}
				break;
			}
			
			case 0b0000011:{
				//lb load byte
				if(funct3==0b000){
					//sign extension
					const int32_t simm = (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
					if(x[rs1]+simm<offset || (x[rs1]+simm-offset)>((32 * 1024)-1)){
						if(x[rs1]+simm==0x10000000){
							//char caractere;
							char caractere=fgetc(terminal_in);
							
							x[rd]=caractere;
							//printf("0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,caractere);
							fprintf(output,"0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,caractere);
						}
						
						else if(x[rs1]+simm==0x10000002){
							char caractere=fgetc(terminal_in);
							ungetc(caractere,terminal_in);
							if(meip && caractere != EOF){
								isr=4;
							}
							else{
								meip = 0;
								isr=1;
							}
							x[rd]=isr;
							//printf("0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,isr);
							fprintf(output,"0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,isr);
						}
						
						else if(x[rs1]+simm==0x10000005){
							//char caractere;
							int resultado=-1;
							char caractere=fgetc(terminal_in);
							if(caractere==EOF){
								resultado=0x60;
							}
							else if(caractere!=EOF){
								resultado=0x61;
							}
							ungetc(caractere,terminal_in);
								x[rd]=resultado;
							//printf("0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,resultado);
							fprintf(output,"0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,resultado);
						}
						
						
						else{
							erroL=x[rs1]+simm;
							erro=5;
						}
						
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+simm-offset,1,0,0,1);
						//printf("0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm,(int32_t)(int8_t)mem[x[rs1]+simm-offset]);
						fprintf(output,"0x%08x:lb    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,x[rs1]+ imm, (int32_t)(int8_t)mem[x[rs1]+simm-offset]);
						if(rd != 0) x[rd]= (int32_t)(int8_t)mem[x[rs1]+simm-offset];
						
					}
					
				}
				//lh load half-word
				if(funct3==0b001){
					const int32_t simm = (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
					if(x[rs1]+simm<offset || (x[rs1]+simm-offset)>((32 * 1024)-1)){
						erroL=x[rs1]+simm;
						erro=5;
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+simm-offset,1,0,0,2);
						//printf("0x%08x:lh    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1], x_label[rd] ,x[rs1]+imm, (int32_t)((int16_t) (mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8))));
						fprintf(output,"0x%08x:lh    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1], x_label[rd] ,x[rs1]+imm,(int32_t)((int16_t) (mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8))));
						if(rd!=0){
							x[rd]=(int32_t)((int16_t)(mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8)));
						}
					}
					
				}
				//lw load word
				if(funct3==0b010){
					//sign extension
					const int32_t simm = (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
					
					
					if(x[rs1]+simm<offset || (x[rs1]+simm-offset)>((32 * 1024)-1)){
						//PENDENTE UART
						if(x[rs1]+simm==0x0c001000){
							x[rd]=pending;
							//printf("0x%08x:lw    %s,0x%03x(%s)    %s=mem[0x%08x]=0x%08x\n",pc,x_label[rd],imm,x_label[rs1],x_label[rd],x[rs1]+simm,pending);
							fprintf(output,"0x%08x:lw    %s,0x%03x(%s)    %s=mem[0x%08x]=0x%08x\n",pc,x_label[rd],imm,x_label[rs1],x_label[rd],x[rs1]+simm,pending);
						}
						
						//HABILITADOR UART
						else if(x[rs1]+simm==0x0c002000){
							x[rd]=enable;
							//printf("0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],imm,x_label[rs1],x_label[rd],x[rs1]+simm,enable);
							fprintf(output,"0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],imm,x_label[rs1],x_label[rd],x[rs1]+simm,enable);
						}
						
						//PRIORIDADE UART
						else if(x[rs1]+simm>=0x0c000000 && x[rs1]+simm<=0x0c00007c){
							x[rd]=priority[(x[rs1]+simm)-0x0c000000];
							//printf("0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,priority[(x[rs1]+simm)-0x0c000000]);
							fprintf(output,"0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,priority[(x[rs1]+simm)-0x0c000000]);
						}
						//TRESHHOLD UART
						else if(x[rs1]+simm==0x0c200000){
							x[rd]=treshHold;
							//printf("0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,treshHold);
							fprintf(output,"0x%08x:lw    %s,0x%03x(%s)       %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,treshHold);
						}
						//CLAIM UART vai percorrer o priority em busca da de maior prioridade
						else if(x[rs1]+simm==0x0c200004){
							int iAux=0;
							if(prioritario==0){
								for(int i=0;i<32;i++){
									if(priority[i]>= prioritario){
										prioritario=priority[i];
										iAux=i;
									}
								}
							}
							else{
								iAux=prioritario;
							}
							x[rd]=iAux;
							//printf("0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,iAux);
							fprintf(output,"0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n" ,pc,x_label[rd],simm,x_label[rs1],x_label[rd],x[rs1]+simm,iAux);
						}
						
						else{
							erroL=x[rs1]+simm;
							erro=5;
						}
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+simm-offset,1,0,0,3);
						//printf("0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1], x_label[rd] ,x[rs1]+simm,(int32_t)(mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8) |(mem[x[rs1] + simm + 2-offset] << 16) |(mem[x[rs1] + simm + 3-offset] << 24)));
						fprintf(output,"0x%08x:lw    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1], x_label[rd] ,x[rs1]+simm,(int32_t)(mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8) |(mem[x[rs1] + simm + 2-offset] << 16) |(mem[x[rs1] + simm + 3-offset] << 24)));
						if(rd!=0){
							x[rd]=(int32_t)(mem[x[rs1]+simm-offset]|(mem[x[rs1] + simm + 1-offset] << 8) |(mem[x[rs1] + simm + 2-offset] << 16) |(mem[x[rs1] + simm + 3-offset] << 24));
							
						}
					}
				}
				//lbu load byte unsigned
				if(funct3==0b100){
					const int32_t simm = (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
					const int32_t immu = simm;
					
					if(x[rs1]+simm<offset || (x[rs1]+simm-offset)>((32 * 1024)-1)){
						erroL=x[rs1]+immu;
						erro=5;
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+immu-offset,1,0,0,1);
						//printf("0x%08x:lbu    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,(uint32_t)x[rs1]+imm,(uint32_t)mem[x[rs1]+immu-offset]);
						fprintf(output,"0x%08x:lbu    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],imm,x_label[rs1],x_label[rd] ,(uint32_t)x[rs1]+imm,(uint32_t)mem[x[rs1]+immu-offset]);
						if(rd != 0) x[rd]= (uint32_t)mem[x[rs1]+immu-offset];
					}
				}
				//lhu load half-world unsigned
				if(funct3==0b101){
					const int32_t simm = (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
					const int32_t immu = simm;
					if(x[rs1]+simm<offset || (x[rs1]+simm-offset)>((32 * 1024)-1)){
						erroL=x[rs1]+immu;
						erro=5;
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+immu-offset,1,0,0,2);
						//printf("0x%08x:lhu    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],immu,x_label[rs1], x_label[rd] ,x[rs1]+immu,(uint32_t)(mem[x[rs1]+immu-offset]|(mem[x[rs1] + immu + 1-offset] << 8)));
						fprintf(output,"0x%08x:lhu    %s,0x%03x(%s)        %s=mem[0x%08x]=0x%08x\n",pc, x_label[rd],immu,x_label[rs1], x_label[rd] ,x[rs1]+immu, (uint32_t)(mem[x[rs1]+immu-offset]|(mem[x[rs1] + immu + 1-offset] << 8)));
						if(rd != 0)x[rd]= (uint32_t)(mem[x[rs1]+immu-offset]|(mem[x[rs1] + immu + 1-offset] << 8));
					}
				}
				
				break;
			}	
			
			//Registradores de Controle e de Status (CSR)
			case 0b1110011:{
				const uint16_t cs=imm;
				int idxCSR=-1;
				switch(cs){
					case 0x300: idxCSR=0;
						break;
					case 0x304: idxCSR=1;
						break;
					case 0x305: idxCSR=2;
						break;
					case 0x341: idxCSR=3;
						break;
					case 0x342: idxCSR=4;
						break;
					case 0x343: idxCSR=5;
						break;
					case 0x344: idxCSR=6;
						break;
				}
				
				
				
				//csrrw CSR read and write
				if(funct3==0b001){
					
					//printf("0x%08x:csrrw    %s,%s,%s    %s=%s=0x%08x,%s=%s=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],x[rs1]);
					fprintf(output,"0x%08x:csrrw    %s,%s,%s    %s=%s=0x%08x,%s=%s=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],x[rs1]);
					if(rd!=0){
						x[rd]= csr[idxCSR];
					}
					csr[idxCSR]= x[rs1];
					
				}
				
				//csrrs CSR read and set bits
				if(funct3==0b010){
					
					//printf("0x%08x:csrrs    %s,%s,%s    %s=%s=0x%08x,%s|=%s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],csr[idxCSR],x[rs1],csr[idxCSR]|x[rs1]);
					fprintf(output,"0x%08x:csrrs    %s,%s,%s    %s=%s=0x%08x,%s|=%s=0x%08x|0x%08x=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],csr[idxCSR],x[rs1],csr[idxCSR]|x[rs1]);
					if(rd!=0){
						x[rd]= csr[idxCSR];
					}
					csr[idxCSR]= x[rs1] | csr[idxCSR];
					
				}
				
				//csrrc CSR read and clear bits
				if(funct3==0b011){
					
					//printf("0x%08x:csrrc    %s,%s,%s    %s=%s=0x%08x,%s&~=%s=0x%08x&~0x%08x=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],csr[idxCSR],x[rs1],csr[idxCSR] & (~x[rs1]));
					fprintf(output,"0x%08x:csrrc    %s,%s,%s    %s=%s=0x%08x,%s&~=%s=0x%08x&~0x%08x=0x%08x\n",pc,x_label[rd],csr_label[idxCSR],x_label[rs1],x_label[rd],csr_label[idxCSR],csr[idxCSR],csr_label[idxCSR],x_label[rs1],csr[idxCSR],x[rs1],csr[idxCSR] & (~x[rs1]));
					if(rd!=0){
						x[rd]= csr[idxCSR];
					}
					csr[idxCSR]= csr[idxCSR] & (~x[rs1]);
					
				}
				
				//mret  machine mode trap handler return
				if(funct3 == 0b000 && imm == 0b001100000010){
					//printf("0x%08x:mret        pc=0x%08x\n",pc,csr[3]);
					fprintf(output,"0x%08x:mret        pc=0x%08x\n",pc,csr[3]);
					pc=csr[3]-4;
					//alterando o mstatus
					uint32_t mstatusTemp = csr[0];
					csr[0]= (((mstatusTemp>>7) &1)<<3) | 0b1<<7 | 0b0<<11;
					
				}
				//ecall enviroment call
				if(funct3 == 0b000 && imm == 0b0){
					//printf("0x%08x:ecall\n",pc);
					fprintf(output,"0x%08x:ecall\n",pc);
					erro=11;
				}
				
				//ebreak
				if(funct3 == 0b000 && imm == 1) {
					cacheI(validsI, linhasCacheI, blocksI,pc-4,0);
					cacheI(validsI, linhasCacheI, blocksI,pc+4,0);
					// Outputting instruction to console
					//printf("0x%08x:ebreak", pc);
					fprintf(output,"0x%08x:ebreak", pc);
					// Retrieving previous and next instructions
					const uint32_t previous = ((uint32_t*)(mem))[(pc - 4 - offset) >> 2];
					const uint32_t next = ((uint32_t*)(mem))[(pc + 4 - offset) >> 2];
					// Halting condition
            		if(previous == 0x01f01013 && next == 0x40705013) run = 0;
				}
				
				
				break;
			}
			
			
			
			
			
			
			
			
			
			
			
			
			
			//TIPO S
			case 0b0100011:{
				//sb store byte
				if(funct3==0b000){
					////printf("0x%08x\n",x[rs2]);
					int32_t immSe = (immS>>11)&1?(immS | 0xFFFFF000) : immS;
					if(x[rs1]+immSe<offset || (x[rs1]+immSe-offset)>((32 * 1024)-1)){
						
						if(x[rs1]+immSe==0x10000000){
							//printf("0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
							fprintf(output,"0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
							fprintf(terminal_out,"%c" ,x[rs2]&0xFF);
							if(ier!=0 && enable==0x400){
								csr[6]= msip<<3 | mtip<<7 | 0b1<<11;
								meip=1;
							}
						}
						
						else if(x[rs1]+immSe==0x10000001){
							ier=x[rs2];
							//printf("0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
							fprintf(output,"0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
							if(ier!=0 && enable==0x400){
								csr[6]= msip<<3 | mtip<<7 | 0b1<<11;
								meip=1;
							}
						}
						
						
						else{
							erroS=x[rs1]+immSe;
							erro=7;
						}
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+immSe-offset,2,0,x[rs2],1);
						//printf("0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
						fprintf(output,"0x%08x:sb    %s,0x%03x(%s)        mem[0x%08x]=0x%02x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFF);
						mem[x[rs1]+immSe-offset]= x[rs2]& 0xFF;
					
					}
				}
				//sh store half-word
				if(funct3==0b001){
					int32_t immSe = (immS>>11)&1?(immS | 0xFFFFF000) : immS;
					if(x[rs1]+immSe<offset || (x[rs1]+immSe-offset)>((32 * 1024)-1)){
						erroS=x[rs1]+immSe;
						erro=7;
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+immSe-offset,2,0,x[rs2],2);
						//printf("0x%08x:sh    %s,0x%03x(%s)        mem[0x%08x]=0x%04x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFFFF);
						fprintf(output,"0x%08x:sh    %s,0x%03x(%s)        mem[0x%08x]=0x%04x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]& 0xFFFF);
						mem[x[rs1]+immSe-offset]= x[rs2]& 0xFF;
						mem[x[rs1]+immSe-offset+1] = (x[rs2] >> 8) & 0xFF;
					}
				}
				
				//sw store word
				if(funct3==0b010){
					int32_t immSe = (immS>>11)&1?(immS | 0xFFFFF000) : immS;
					
					if(x[rs1]+immSe<offset || (x[rs1]+immSe-offset)>((32 * 1024)-1)){
						//Software Interruption
						if(x[rs1]+immSe==0x02000000){
							if(x[rs2]==1){
								csr[6]= 0b1<<3 | mtip<<7 | meip<<11;
								msip=1;
							}
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//Time Interruption
						//upper do mtime
						else if(x[rs1]+immSe==0x0200bffc){
							mtime= mtime|(x[rs2]<<31);
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//lower do mtime
						else if(x[rs1]+immSe==0x0200bff8){
							mtime= mtime|x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//upper do mtimecmp
						else if(x[rs1]+immSe==0x02004004){
							mtimecmp=mtimecmp|(x[rs2]<<31);
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//lower do mtimecmp
						else if(x[rs1]+immSe==0x02004000){
							mtimecmp=mtimecmp|(x[rs2]);
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//PRIORIDADE UART
						else if(x[rs1]+immSe>=0x0c000000 && x[rs1]+immSe<=0x0c00007c){
							priority[((x[rs1]+immSe)-0x0c000000)/4]=x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//HABILITADOR UART
						else if(x[rs1]+immSe==0x0c002000){
							enable=x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//PENDENTE UART
						else if(x[rs1]+immSe==0x0c001000){
							pending=x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//TRESHHOLD UART
						else if(x[rs1]+immSe==0x0c200000){
							treshHold=x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						//CLAIM UART setando
						else if(x[rs1]+immSe==0x0c200004){
							if(isr == 1)csr[6]= msip<<3 | mtip<<7 | 0b0<<11;
							prioritario=x[rs2];
							//printf("0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
							fprintf(output,"0x%08x:sw    %s,0x%03x(%s)    mem[0x%08x]=0x%08x\n",pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						}
						else{
							erroS=x[rs1]+immSe;
							erro=7;
						}	
					}
					else{
						cacheD(validsD, linhasCacheD, blocksD,x[rs1]+immSe-offset,2,0,x[rs2],3);
						//printf("0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						fprintf(output,"0x%08x:sw    %s,0x%03x(%s)        mem[0x%08x]=0x%08x\n" ,pc,x_label[rs2],immS,x_label[rs1],x[rs1]+immSe,x[rs2]);
						mem[x[rs1]+immSe-offset]= x[rs2]& 0xFF;
						mem[x[rs1]+immSe-offset+1] = (x[rs2] >> 8) & 0xFF;
						mem[x[rs1]+immSe-offset+2] = (x[rs2] >> 16) & 0xFF;
						mem[x[rs1]+immSe-offset+3] = (x[rs2] >> 24) & 0xFF;
					}
				}
				
				break;
			}
			
			//TIPO B
			case 0b1100011:{
				//beq branch if equal
				if(funct3==0b000){
					uint16_t immBS = immB<<1;
					const uint32_t u1= ((int32_t)x[rs1]==(int32_t)x[rs2])? 1 : 0;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					int32_t resultado;
					//immBe<<=1;
					(u1==1)?resultado=pc+immBe : (resultado= pc+4);
					//printf("0x%08x:beq    %s,%s,0x%03x        (0x%08x==0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:beq    %s,%s,0x%03x        (0x%08x==0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						erro=1;
					}
				}
				
				
				//bne branch if not equal
				if(funct3==0b001){
					uint16_t immBS = immB<<1;
					const uint32_t u1= ((int32_t)x[rs1]!=(int32_t)x[rs2])? 1 : 0;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					int32_t resultado;
					//immBe<<=1;
					(u1==1)?(resultado=pc+immBe) : (resultado= pc+4);
					//printf("0x%08x:bne    %s,%s,0x%03x        (0x%08x!=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:bne    %s,%s,0x%03x        (0x%08x!=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						erro=1;
					}
				}
			
				//blt branch if less than
				if(funct3==0b100){
					uint16_t immBS = immB<<1;
					const uint32_t u1= ((int32_t)x[rs1]<(int32_t)x[rs2])? 1 : 0;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					int32_t resultado;
					//immBe<<=1;
					(u1==1)?resultado=pc+immBe : (resultado= pc+4);
					//printf("0x%08x:blt    %s,%s,0x%03x        (0x%08x<0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:blt    %s,%s,0x%03x        (0x%08x<0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					//if(u1==0){resultado-=4;}
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						erro=1;
					}
				}
				//bge branch if greater or  equal
				if(funct3==0b101){
					uint16_t immBS = immB<<1;
					const uint32_t u1= ((int32_t)x[rs1]>=(int32_t)x[rs2])? 1 : 0;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					int32_t resultado;
					//immBe<<=1;
					(u1==1)?resultado=pc+immBe : (resultado= pc+4);
					//printf("0x%08x:bge    %s,%s,0x%03x        (0x%08x>=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:bge    %s,%s,0x%03x        (0x%08x>=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					//if(u1==0){resultado-=4;}
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						erro=1;
					}
				}
				//bltu branch if less than unsigned
				if(funct3==0b110){
					uint16_t immBS = immB<<1;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					const uint32_t u1= ((uint32_t)x[rs1]<(uint32_t)x[rs2])? 1 : 0;
					uint32_t resultado;
					//immBu<<=1;
					(u1==1)?resultado=pc+immBe : (resultado= pc+4);
					//printf("0x%08x:bltu    %s,%s,0x%03x        (0x%08x<0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:bltu    %s,%s,0x%03x        (0x%08x<0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					//if(u1==0){resultado-=4;}
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						erro=1;
					}
				}
				//bgeu branch if greater or  equal unsigned
				if(funct3==0b111){
					uint16_t immBS = immB<<1;
					int32_t immBe=(immBS&0x1000)?(immBS | 0xFFFFE000) : immBS;
					const uint32_t u1= ((uint32_t)x[rs1]>=(uint32_t)x[rs2])? 1 : 0;
					uint32_t resultado;
					
					(u1==1)?resultado=pc+immBe : (resultado= pc+4);
					//printf("0x%08x:bgeu    %s,%s,0x%03x        (0x%08x>=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					fprintf(output,"0x%08x:bgeu    %s,%s,0x%03x        (0x%08x>=0x%08x)=%d->pc=0x%08x\n",pc,x_label[rs1],x_label[rs2],immB,x[rs1],x[rs2],u1,resultado);
					//if(u1==0){resultado-=4;}
					resultado-=4;
					pc=resultado;
					
					if(pc+4<offset || pc+4>(offset+(32*1024))){
						
						erro=1;
					}
				}
				
				
				
				break;
			}
			
			
			
			
			
			
			//TIPO U
			//auipc add upper immediate to pc
			case 0b0010111:{
				//printf("0x%08x:auipc    %s,0x%05x        %s=0x%08x+0x%08x=0x%08x\n",pc, x_label[rd],instruction>>12,x_label[rd],pc,(instruction>>12)<<12 ,pc+((instruction>>12)<<12));
				fprintf(output,"0x%08x:auipc    %s,0x%05x        %s=0x%08x+0x%08x=0x%08x\n",pc, x_label[rd],instruction>>12,x_label[rd],pc,(instruction>>12)<<12 ,pc+((instruction>>12)<<12));
				if(rd!=0) x[rd]= pc+((instruction>>12)<<12);
				break;
			}
			//lui load upper immediate
			case 0b0110111:{
				//printf("0x%08x:lui    %s,0x%05x        %s=0x%08x\n",pc,x_label[rd],((instruction>>12)),x_label[rd],((instruction>>12))<<12);
				fprintf(output,"0x%08x:lui    %s,0x%05x        %s=0x%08x\n",pc,x_label[rd],((instruction>>12)),x_label[rd],((instruction>>12))<<12);
				if(rd!=0) x[rd]=((instruction>>12)<<12);
				break;
			}
			
			
			
			
			
			
			
			
			
			
			
			// J type (1101111)
			case 0b1101111:{
				// Performing sign extension in immediate field
				const uint32_t simm = (imm20 >> 19) ? (0xFFF00000 | imm20) : (imm20);
				// Calculating operation address
				const uint32_t address = pc + (simm << 1);
				// Outputting instruction to console
				//printf("0x%08x:jal    %s,0x%05x        pc=0x%08x,%s=0x%08x\n", pc, x_label[rd], imm20, address, x_label[rd], pc + 4);
				fprintf(output,"0x%08x:jal    %s,0x%05x        pc=0x%08x,%s=0x%08x\n", pc, x_label[rd], imm20, address, x_label[rd], pc + 4);
				// Updating register if not x[0] (zero)
				if(rd != 0) x[rd] = pc + 4;
				// Setting next pc minus 4
				pc = address - 4;
				
				if(pc+4<offset || pc+4>(offset+(32*1024))){
						
						erro=1;
					}
				// Breaking case
				break;}
			// Unknown
			default:{
				erro=2;
			}
				
				// Outputting error message
				////printf("error: unknown instruction opcode at pc = 0x%08x\n", pc);
				////printf("Instruction at pc=0x%08X: 0x%08X\n", pc, instruction);
				// Halting simulation
				//run = 0;
		}
		// Incrementing pc by 4
		pc = pc + 4;


		//Exceptions
		
		//Acess Fault Exception
		if(erro==1){
			cacheI(validsI, linhasCacheI, blocksI,pc,1);
			//printf(">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[0],1,pc,0);
			fprintf(output,">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[0],1,pc,0);
			csr[5]=0;
			csr[4]=1;
			csr[3]=pc;
			//volta ao fluxo normal deinido na memória atraves do mtvec mas os dois primeiros bits são o mode
			pc=(csr[2]>>2)<<2;
		}
		//Illegal Instruction Exception
		else if(erro==2){
			//printf(">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[1],2,pc-4,((uint32_t*)(mem))[(pc-4 - offset) >> 2]);
			fprintf(output,">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[1],2,pc-4,((uint32_t*)(mem))[(pc-4 - offset) >> 2]);
			csr[5]=((uint32_t*)(mem))[(pc-4 - offset) >> 2];
			csr[4]=2;
			csr[3]=pc-4;
			//volta ao fluxo normal deinido na memória atraves do mtvec mas os dois primeiros bits são o mode
			pc=(csr[2]>>2)<<2;
		}
		//Load Fault Exception
		else if(erro==5){
			cacheD(validsD, linhasCacheD, blocksD,erroL-offset,1,1,0,0);
			//printf(">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[2],5,pc-4,erroL);
			fprintf(output,">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[2],5,pc-4,erroL);
			csr[5]=erroL;
			csr[4]=5;
			csr[3]=pc-4;
			//volta ao fluxo normal deinido na memória atraves do mtvec mas os dois primeiros bits são o mode
			pc=(csr[2]>>2)<<2;
		}
		//Store Fault Exception
		else if(erro==7){
			cacheD(validsD, linhasCacheD, blocksD,erroS-offset,2,1,0,0);
			//printf(">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[3],7,pc-4,erroS);
			fprintf(output,">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[3],7,pc-4,erroS);
			csr[5]=erroS;
			csr[4]=7;
			csr[3]=pc-4;
			//volta ao fluxo normal deinido na memória atraves do mtvec mas os dois primeiros bits são o mode
			pc=(csr[2]>>2)<<2;
		}
		//Environment Call Exception
		else if(erro==11){
			//printf(">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[4],11,pc-4,0);
			fprintf(output,">exception:%s         cause=0x%08x,epc=0x%08x,tval=0x%08x\n",e_event[4],11,pc-4,0);
			csr[5]=0;
			csr[4]=11;
			csr[3]=pc-4;
			//volta ao fluxo normal deinido na memória atraves do mtvec mas os dois primeiros bits são o mode
			pc=(csr[2]>>2)<<2;
		}
		const uint32_t mstatusTemp=csr[0];
		//Interruption
		//External Interruption
		if(((mstatusTemp>>3)&0b1)==1 && meip==1 && meie==1){
			//printf(">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[2],0x8000000b,pc,0);
			fprintf(output,">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[2],0x8000000b,pc,0);
			csr[5]=0;
			csr[4]=0x8000000b;
			csr[3]=pc;
			pc=0x80000030;
			// meip=0;
			
			//csr[6]= msip<<3 | mtip<<7 | 0b0<<11;
			//mudando o mstatus
			csr[0]= (((mstatusTemp>>3) &1)<<7) | 0b0<<3 | 0b11<<11;
		}
		//Software Interruption
		else if(((mstatusTemp>>3)&0b1)==1 && msip==1 && msie==1){
			//printf(">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[0],0x80000003,pc,0);
			fprintf(output,">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[0],0x80000003,pc,0);
			csr[5]=0;
			csr[4]=0x80000003;
			csr[3]=pc;
			pc=0x80000010;
			msip=0;
			csr[6]= 0b0<<3 | mtip<<7 | meip<<11;
			//mudando o mstatus
			csr[0]= (((mstatusTemp>>3) &1)<<7) | 0b0<<3 | 0b11<<11;
		}
		//Timer Interruption
		else if(((mstatusTemp>>3)&0b1)==1 && mtip==1 && mtie==1){
			//printf(">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[1],0x80000007,pc,0);
			fprintf(output,">interrupt:%s        cause=0x%08x,epc=0x%08x,tval=0x%08x\n",i_event[1],0x80000007,pc,0);
			csr[5]=0;
			csr[4]=0x80000007;
			csr[3]=pc;
			pc=0x80000020;
			mtip=0;
			csr[6]= msip<<3 | 0b0<<7 | meip<<11;
			mtimecmp=mtime+1000;
			//mudando o mstatus
			csr[0]= (((mstatusTemp>>3) &1)<<7) | 0b0<<3 | 0b11<<11;
		}
		
		
		
		if(erro!=-1){
			//mudando o mstatus
			uint32_t mstatusTemp = csr[0];
			csr[0]= (((mstatusTemp>>3) &1)<<7) | 0b0<<3 | 0b11<<11;
		}
		/*if(interrupt!=-1){
			//mudando o mstatus
			uint32_t mstatusTemp = csr[0];
			csr[0]= (((mstatusTemp>>3) &1)<<7) | 0b0<<4 | 0b11<<11;
		}*/
		if(run==0&& erro!=-1){
			return 12;
		}
		erro=-1;
		
		
		
		
		
		
		
		//if(pc==0x80000108){return 10;}
		//if(i==200){run=0;}
		//if(limite==500){
			//run =0;
		//}
		mtime++;
	}
	float h_hmD=((float)(hitsD)/(float)(hitsD+missesD));
	float h_hmI=((float)(hitsI)/(float)(hitsI+missesI));
	fprintf(output,"\n#cache_mem:dstats        hit=%.4f",h_hmD);
	fprintf(output,"\n#cache_mem:istats        hit=%.4f",h_hmI);
	// Closing input and output files
	free(mem);
	fclose(input);
	fclose(output);
	// fclose(terminal_in);
	// fclose(terminal_out);
	// Outputting separator
	////printf("--------------------------------------------------------------------------------\n");
	// Returning success status
	return 0;
}




