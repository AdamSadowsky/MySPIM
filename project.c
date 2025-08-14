#include "spimcore.h"


//Implements operations on A and B according to the ALU control
void ALU(unsigned A,unsigned B,char ALUControl,unsigned *ALUresult,char *Zero){
if(ALUControl == 0){//add
    *ALUresult = A + B;
} else if(ALUControl == 1){//subtarct
    *ALUresult = A - B;
} else if(ALUControl == 2){//slt
    if((A >> 31) == 1 && (B >> 31) == 1){
        if(A < B){
            *ALUresult = 1;
        } else {
            *ALUresult = 0;
        }
    } else if((A >> 31) == 1 && (B >> 31) == 0){
        *ALUresult = 1;
    }  else if((A >> 31) == 0 && (B >> 31) == 1){
        *ALUresult = 0;
    } else if((A >> 31) == 0 && (B >> 31) == 0){
        if(A < B){
            *ALUresult = 1;
        } else {
            *ALUresult = 0;
        }
    }
} else if(ALUControl == 3){//sltu
    *ALUresult = (A < B);
} else if(ALUControl == 4){//and
    *ALUresult = A & B;
} else if(ALUControl == 5){//or
    *ALUresult = A | B;
} else if(ALUControl == 6){//lui
    *ALUresult = (B << 16);
} else if(ALUControl == 7){//not
    *ALUresult = ~A;
}
if(*ALUresult == 0){
    *Zero = 1;
} else {
    *Zero = 0;
}
}

//In this fucntion we use PC as an index for our *Mem array which stores a character that is then assigned to our *instruction
//We return 1 if *instruction is misaligned or out of bounds
int instruction_fetch(unsigned PC,unsigned *Mem,unsigned *instruction){
    if(PC % 4 != 0){
        return 1;//Halt condition
    }
    if(PC>>2 >= (65536 >> 2)){
        return 1;//halt condition
    }
    *instruction = MEM(PC);
    return 0;
}


//Partitions each instruction into a set size of bits
void instruction_partition(unsigned instruction, unsigned *op, unsigned *r1,unsigned *r2, unsigned *r3, unsigned *funct, unsigned *offset, unsigned *jsec){
    *op = instruction >> 26;            // instruction [31-26]
	*r1 = (instruction << 6) >> 27;     // instruction [25-21]
	*r2 = (instruction << 11) >> 27;	// instruction [20-16]
	*r3 = (instruction << 16) >> 27;	// instruction [15-11]
	*funct = (instruction << 26) >> 26;	// instruction [5-0]
	*offset = (instruction << 16) >> 16;// instruction [15-0]
	*jsec = (instruction << 6) >> 6;  // instruction [25-0]
}



//Decodes each instruction and assigns each variable assigned to control struct a value for each case
int instruction_decode(unsigned op,struct_controls *controls){
    switch(op){
        case 0://R-type
        controls->RegDst = 1;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 7;
        controls->MemWrite = 0;
        controls->ALUSrc = 0;
        controls->RegWrite = 1;
        break;
        case 2://jump
        controls->RegDst = 2;
        controls->Jump = 1;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 2;
        controls->ALUOp = 0;
        controls->MemWrite = 0;
        controls->ALUSrc = 2;
        controls->RegWrite = 2;
        break;
        case 4://beq
        controls->RegDst = 2;
        controls->Jump = 0;
        controls->Branch = 1;
        controls->MemRead = 0;
        controls->MemtoReg = 2;
        controls->ALUOp = 1;
        controls->MemWrite = 0;
        controls->ALUSrc = 0;
        controls->RegWrite = 0;
        break;
        case 8://addi
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 0;
        controls->MemWrite = 0;
        controls->ALUSrc = 1;
        controls->RegWrite = 1;
        break;
        case 10://slti
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 2;
        controls->MemWrite = 0;
        controls->ALUSrc = 1;
        controls->RegWrite = 1;
        break;
        case 11://sltiu
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 3;
        controls->MemWrite = 0;
        controls->ALUSrc = 1;
        controls->RegWrite = 1;
        break;
        case 15://lui
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 6;
        controls->MemWrite = 0;
        controls->ALUSrc = 1;
        controls->RegWrite = 1;
        break; 
        case 35://lw
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 1;
        controls->MemtoReg = 1;
        controls->ALUOp = 0;
        controls->MemWrite = 0;
        controls->ALUSrc = 1;
        controls->RegWrite = 1;
        break;
        case 43://sw
        controls->RegDst = 2;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 2;
        controls->ALUOp = 0;
        controls->MemWrite = 1;
        controls->ALUSrc = 1;
        controls->RegWrite = 0;
        break; 
        default:
        controls->RegDst = 0;
        controls->Jump = 0;
        controls->Branch = 0;
        controls->MemRead = 0;
        controls->MemtoReg = 0;
        controls->ALUOp = 0;
        controls->MemWrite = 0;
        controls->ALUSrc = 0;
        controls->RegWrite = 0;
        return 1;//halt condition
    }
    return 0;
}

//Read the registers stored at index r1 and r2 and stores them
void read_register(unsigned r1,unsigned r2,unsigned *Reg,unsigned *data1,unsigned *data2){
    *data1 = Reg[r1];
    *data2 = Reg[r2];
}

//Checks if sign bit is 1 if so then assigns upper 16 bits to 1 else assigns upper 16 bits to 0
void sign_extend(unsigned offset,unsigned *extended_value){
    if((offset >> 15) & 1){
        offset |= 0xFFFF0000;
        } else {
        offset &= 0x0000FFFF;
    }
        *extended_value = offset;
}

//Checks if ALUSrc is 1 and if so passes extended_value as B for ALU()
//Determines what operation ALUOp corresponds to and calls ALU with the appropriate integer
//If ALUOp is 7 then we must use funct to decipher what operation to pass
int ALU_operations(unsigned data1,unsigned data2,unsigned extended_value,unsigned funct,char ALUOp,char ALUSrc,unsigned *ALUresult,char *Zero){
    int A = data1;
    int B = data2;
    if(ALUSrc == 1){
        B = extended_value;
    }
    if(ALUOp != 7){
        ALU(A, B, ALUOp, ALUresult, Zero);
    } else if(ALUOp == 7 ){
        if(funct == 32){//add
            ALU(A, B, 0, ALUresult, Zero);
        } else if(funct == 34){//subtract
            ALU(A, B, 1, ALUresult, Zero);
        } else if(funct == 42){//slt
            ALU(A, B, 2, ALUresult, Zero);
        } else if(funct == 43){//sltu
            ALU(A, B, 3, ALUresult, Zero);
        } else if(funct == 36){//and
            ALU(A, B, 4, ALUresult, Zero);
        } else if(funct == 37){//or
            ALU(A, B, 5, ALUresult, Zero);
        } else { 
            return 1;
        }
    }
    return 0;
}

//Determines if we read or write to memory or neither
int rw_memory(unsigned ALUresult,unsigned data2,char MemWrite,char MemRead,unsigned *memdata,unsigned *Mem){
    if((MemRead || MemWrite) && (((ALUresult % 4) != 0) || (ALUresult>>2) >= (65536 >> 2))){
        return 1;
    }
    if(MemWrite == 1){
        Mem[ALUresult>>2] = data2;
    }
    if(MemRead == 1){
        *memdata = Mem[ALUresult>>2];
    }
    return 0;
}


//Writes the memdata to a specific register depending on the value of RegDst and RegWrite and MemtoWrite
void write_register(unsigned r2,unsigned r3,unsigned memdata,unsigned ALUresult,char RegWrite,char RegDst,char MemtoReg,unsigned *Reg){
    if(RegWrite == 1 && MemtoReg == 1){
        if(RegDst == 1){
            Reg[r3] = memdata;
        } else if(RegDst == 0){
            Reg[r2] = memdata;
        }
    } else if(RegWrite == 1 && MemtoReg == 0){
        if(RegDst == 1){
            Reg[r3] = ALUresult;
        } else if(RegDst == 0){
            Reg[r2] = ALUresult;
        }
    }
}

//Updates the program counter
void PC_update(unsigned jsec,unsigned extended_value,char Branch,char Jump,char Zero,unsigned *PC){
    *PC += 4;
if (Jump) {
    *PC = (*PC & 0xF0000000)  | (jsec << 2);
} else if (Branch && Zero) {
    *PC = (extended_value << 2) + *PC;
}
}

