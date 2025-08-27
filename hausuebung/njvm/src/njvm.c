#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "bigint/bigint/build/include/bigint.h"
#include "bigint/bigint/build/include/support.h"
#define HALT 0
#define PUSHC 1
#define ADD 2
#define SUB 3
#define MUL 4
#define DIV 5
#define MOD 6
#define RDINT 7
#define WRINT 8
#define RDCHR 9
#define WRCHR 10
#define PUSHG 11
#define POPG 12
#define ASF 13
#define RSF 14
#define PUSHL 15
#define POPL 16
#define EQ 17
#define NE 18
#define LT 19
#define LE 20
#define GT 21
#define GE 22
#define JMP 23
#define BRF 24
#define BRT 25
#define CALL 26
#define RET 27
#define DROP 28
#define PUSHR 29
#define POPR 30
#define DUP 31
#define NEW 32
#define GETF 33
#define PUTF 34
#define NEWA 35
#define GETFA 36
#define PUTFA 37
#define GETSZ 38
#define PUSHN 39
#define REFEQ 40
#define REFNE 41

#define N_BYTES(n) ((n)*1024)
#define STACKITEMS 1000000
#define IMMEDIATE(x) ((x) & 0x00FFFFFF)
#define SIGN_EXTEND(i) ((i) & 0x00800000 ? (i) \
                        | 0xFF000000 : (i))

#define MSB (1 << (8 * sizeof(unsigned int) - 1))
#define BROKEN_HEART (1 << (8 * sizeof(unsigned int) - 2))
#define IS_PRIM(objRef) (((objRef)->size & MSB) == 0)
#define IS_BROKEN(objRef) (((objRef)->size & BROKEN_HEART) != 0)
#define GET_SIZE(objRef) ((objRef)->size & ~MSB)
#define GET_REFS(objRef) ((ObjRef*)(objRef)->data)

#define VM_Version 8

bool stackErstellt=false;
bool HeapErstellt=false;
bool bool_gcpurge=false;

int stack_variable=0;
int *stack_pointer=&stack_variable;
//int stack[STACKITEMS];
//int rvr_variable=0;
//int *rv=&rvr_variable;
int n;
int frame_p=0;
//int wfp=0;
int counter_variable=0;
int *counter=&counter_variable;
int global_variable = 0;
int *global_variable_pointer = &global_variable;
//typedef int Objekt;
int Objektanzahl=0;
int ObjektBytesanzahl=0;
int lebende_Objekte=0;
int lebende_Objekte_Bytes=0;


typedef struct objref{
    void* forward_pointer;
    unsigned int size;
    unsigned char data [1];
} *ObjRef;



ObjRef *sda;
ObjRef rv;



typedef struct {
    bool isObjRef;
    union {
        ObjRef objRef;
        int nummer;
    } u;
} StackSlot;

//StackSlot stacks[STACKITEMS];
StackSlot *stacks;
unsigned char *heap= NULL;
unsigned char *Ziel_heap=NULL;
unsigned char *Quell_heap=NULL;
unsigned char *freizeiger=NULL;
size_t haelfte=0;
size_t sda_size;

void gcpurge() {
    memset(Quell_heap, 0, haelfte);
}

ObjRef ObjektKopieren(ObjRef orig) {
    if(orig==NULL) {return NULL;}

    size_t data_size;
    if (IS_PRIM(orig)) {
        data_size = orig->size;
    } else {
        data_size = GET_SIZE(orig) * sizeof(ObjRef);
    }

    size_t total_size = sizeof(struct objref) + data_size;
    if(freizeiger+total_size>Ziel_heap+haelfte) {
        fprintf(stderr,
    "Fehler bei CopyObjektToFreeMem: nicht genug Speicher\n"
    "freizeiger: %p\n"
    "Ziel_heap: %p\n"
    "total_size: %zu\n"
    "verfügbar: %zu\n",
    (void *)freizeiger,
    (void *)Ziel_heap,
    total_size,
    (size_t)(Ziel_heap + haelfte - freizeiger));
        exit(1);
    }

    ObjRef copy=(ObjRef)freizeiger;

    freizeiger = freizeiger + total_size;
   // printf("ObjektKopieren %p\n",(void *)sda[1]);

    if (IS_PRIM(orig)) {
        copy->size = orig->size;
        for (size_t i = 0; i < orig->size; i++) {
            copy->data[i] = orig->data[i];

        }
        copy->forward_pointer=orig->forward_pointer;
    } else {
        copy->size = GET_SIZE(orig) |MSB;
        for (size_t i = 0; i < GET_SIZE(orig); i++) {
            GET_REFS(copy)[i] =GET_REFS(orig)[i];

        }
        copy->forward_pointer=orig->forward_pointer;
    }

    return copy;

}



ObjRef relocate(ObjRef orig) {
    ObjRef copy;
   // printf("orig %p\n",(void *) orig);

    if(orig==NULL) {
        copy=NULL;
    }else if(IS_BROKEN(orig)) {
        copy=orig->forward_pointer;
    }else {
        lebende_Objekte++;
        if(IS_PRIM(orig)) {
            size_t lebend=sizeof(struct objref)+orig->size;
            lebende_Objekte_Bytes+=lebend;
        }else {
            size_t lebend=sizeof(struct objref) + GET_SIZE(orig)* sizeof(ObjRef);
            lebende_Objekte_Bytes+=lebend;
        }
        copy=ObjektKopieren(orig);
        orig->size=orig->size|BROKEN_HEART;
        orig->forward_pointer=copy;
    }
    //printf("copy = %p\n",(void *)copy);
    return copy;
}


void scan(void) {
    unsigned char *scan = Ziel_heap;
    while (scan !=freizeiger) {
        ObjRef obj = (ObjRef)scan;
       // printf("obj %d\n",IS_PRIM(obj));
       //printf("obj = %p, brokenHeart = %d, size = %u, scan = %p\n", (void*)obj,IS_BROKEN(obj), obj->size,scan);

        if (!IS_PRIM(obj)) {
     //       printf("Nicht-prim Objekt wird gescannt\n");
            for (int i = 0; i < GET_SIZE(obj); i++) {
                //printf("scan %d\n",GET_SIZE(obj));
                GET_REFS(obj)[i] = relocate(GET_REFS(obj)[i]);

            }
            scan += sizeof(struct objref) + GET_SIZE(obj)* sizeof(ObjRef);
        }else {

         //   printf("Prim Objekt, weiter...\n");
            scan += sizeof(struct objref) + obj->size;
        }

    }

}

void relocateRoots(void) {

  //  printf("%p\n",(void *)sda[1]);
   for(int i=0;i<sda_size;i++) {
// printf(">>> Vor GC: sda[%d] = %p\n", i, (void*)sda[i]);
        sda[i]=relocate(sda[i]);
     //  printf(">>> Nach GC: sda[%d] = %p\n", i, (void*)sda[i]);
    }

    rv = relocate(rv);
    if (stack_pointer == NULL) {
        fprintf(stderr, "Fehler: stack_pointer ist NULL!\n");
        exit(1);
    }



    for (int i = 0; i < *stack_pointer; i++) {
        if ((stacks[i].isObjRef)) {
            stacks[i].u.objRef = relocate(stacks[i].u.objRef);
        }
    }

    bip.op1 = relocate(bip.op1);
    bip.op2 = relocate(bip.op2);
    bip.res = relocate(bip.res);
    bip.rem = relocate(bip.rem);


}

void* mallocen(size_t size) {
    unsigned char* Ziel_heap_end= Ziel_heap + haelfte;
    if(freizeiger + size> Ziel_heap_end) {
        Objektanzahl=0;
        ObjektBytesanzahl=0;
        lebende_Objekte_Bytes=0;
        lebende_Objekte=0;

        unsigned char* temp = Ziel_heap;
        Ziel_heap = Quell_heap;
        Quell_heap = temp;
        freizeiger = Ziel_heap;

        Ziel_heap_end = Ziel_heap + haelfte;

        relocateRoots();
        scan();
        if (bool_gcpurge) {
            gcpurge();
        }
        if (freizeiger + size > Ziel_heap_end) {
            fprintf(stderr, "GC konnte nicht genug Speicher freiräumen\n");
            exit(1);
        }
    }
    void* speicher = freizeiger;

    freizeiger+=size;

    return speicher;
}

void gcstats() {
    printf("Garbage Collector:\n");
    printf("    %d objects (%d bytes) allocated since last collection\n",Objektanzahl,ObjektBytesanzahl);
    printf("    %d objects (%d bytes) copied during this collection\n",lebende_Objekte,lebende_Objekte_Bytes);
    printf("    %d of %d bytes free after this collection\n",(int)haelfte-lebende_Objekte_Bytes,(int)haelfte);
}


ObjRef newCompoundObjects(int numObjRef) {
    size_t size_needed = sizeof(struct objref) + numObjRef * sizeof(ObjRef);
    unsigned char* Ziel_heap_end= Ziel_heap + haelfte;

    if (freizeiger + size_needed > Ziel_heap_end) {

        Objektanzahl=0;
        ObjektBytesanzahl=0;
        lebende_Objekte_Bytes=0;
        lebende_Objekte=0;
        unsigned char* temp = Ziel_heap;
        Ziel_heap = Quell_heap;
        Quell_heap = temp;
        freizeiger = Ziel_heap;
        Ziel_heap_end = Ziel_heap + haelfte;
        relocateRoots();
        scan();
        if (bool_gcpurge) {
            gcpurge();
        }

        if (freizeiger + size_needed > Ziel_heap_end) {
            fprintf(stderr, "GC konnte nicht genug Speicher freiräumen\n");
            exit(1);
        }

    }
    size_t grosse = sizeof(struct objref) + numObjRef * sizeof(ObjRef);
    ObjRef obj = mallocen(grosse);
obj->size = numObjRef | MSB;

    memset(GET_REFS(obj), 0, numObjRef * sizeof(ObjRef));



    obj->forward_pointer = NULL;

    Objektanzahl++;
    ObjektBytesanzahl+=grosse;
    return obj;

}


/*ObjRef newCompoundObject(int numObjRef) {
    ObjRef speicher=mallocen(sizeof(struct objref)+(numObjRef-1)*sizeof(ObjRef));
    if(!speicher) {
        printf("Compound konnte nicht hergestellt werden\n");
        exit(1);
    }

    speicher->size= numObjRef |MSB;
    return speicher;
}
*/
void *newPrimObject(int dataSize) {
    if (dataSize <= 0) {
        printf("newPrimObject: dataSize muss > 0 sein\n");
        exit(1);
    }
    unsigned char* Ziel_heap_end=Ziel_heap+haelfte;
    size_t grosse = sizeof(struct objref) + dataSize;
    if (freizeiger + grosse > Ziel_heap_end) {
        Objektanzahl=0;
        ObjektBytesanzahl=0;
        lebende_Objekte_Bytes=0;
        lebende_Objekte=0;
       // printf("GC wird gemacht\n");

        unsigned char* temp = Ziel_heap;
        Ziel_heap = Quell_heap;
        Quell_heap = temp;
        freizeiger = Ziel_heap;
        Ziel_heap_end = Ziel_heap + haelfte;

        relocateRoots();
        scan();
        if (bool_gcpurge) {
            gcpurge();
        }

        if (freizeiger + grosse > Ziel_heap_end) {
            fprintf(stderr, "GC konnte nicht genug Speicher freiräumen\n");
            exit(1);
        }

    }



    ObjRef speicher=mallocen(grosse);
    speicher->size = dataSize;
    speicher->forward_pointer = NULL;
    memset(speicher->data, 0, dataSize);
    Objektanzahl++;
    ObjektBytesanzahl+=grosse;
    return speicher;
}


/*void *newPrimiObject(int numBytes) {
    ObjRef obj = calloc(1, sizeof(struct objref) + sizeof(ObjRef) * (numBytes - 1));
    if (!obj) {
        fprintf(stderr, "Fehler: Kein Speicher für Array\n");
        exit(1);
    }
    obj->size = numBytes;

    return obj;
}

*/


void pushNummer(StackSlot stacks[],int *stack_pointer ,int pushing_number) {
    if (*stack_pointer < STACKITEMS) {
        stacks[*stack_pointer].isObjRef = false;
        stacks[*stack_pointer].u.nummer = SIGN_EXTEND(pushing_number);
        (*stack_pointer)++;
      //  printf("pushnummer= %d\n",*stack_pointer);
    } else {
        printf("pushNummer error\n");
    }
}
void pushObjekt(StackSlot stacks[],int *stack_pointer ,ObjRef pushing_object) {
    if (*stack_pointer < STACKITEMS) {
        stacks[*stack_pointer].isObjRef = true;
        stacks[*stack_pointer].u.objRef = pushing_object;
        (*stack_pointer)++;

            // printf("%08x\n",pushing_object->size);


      //  printf("An Stelle %d gepusht %d mit isObjRef = %d\n", *stack_pointer-1,*(int *)pushing_object->data,stacks[*stack_pointer-1].isObjRef);
    } else {
            printf("pushObjekt error\n");
    }
}
int popNummer(StackSlot stacks[],int *stack_pointer) {
    if (*stack_pointer > 0 && stacks[*stack_pointer-1].isObjRef==false) {
        (*stack_pointer)--;
        //printf("Die Stelle %d gepopt die Nummer = %d\n", *stack_pointer,stacks[*stack_pointer].u.nummer);
        return stacks[*stack_pointer].u.nummer;
    }else {
    printf("popNummer error\n");
        printf("%hhd\n",stacks[*stack_pointer].isObjRef);
        exit(1);
    }

}
ObjRef popObjekt(StackSlot stacks[],int *stack_pointer) {
    if (*stack_pointer > 0 && stacks[*stack_pointer-1].isObjRef==true) {
        (*stack_pointer)--;
      //  printf("Die Stelle %d Objekt gepopt = %d\n",*stack_pointer,*(int *)stacks[*stack_pointer].u.objRef->data);
        return stacks[*stack_pointer].u.objRef;

    }else {
       // printf("stack_pointer = %d   ,isObjRef = %hhd\n",*stack_pointer-1,stacks[*stack_pointer-1].isObjRef);
        printf("Error popObjekt");
        exit(1);
    }

}


void add(StackSlot stacks[], int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);
    bigAdd(); // setzt bip.res

    pushObjekt(stacks, stack_pointer, bip.res);

    // Ausgabe
    ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bip.op1 = tmp;
}


void sub(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);

    bigSub();
    //printf("sp= %d\n",*stack_pointer);
    pushObjekt(stacks, stack_pointer, bip.res);

    // Ausgabe
    ObjRef tmp = bip.op1;
    bip.op1 = bip.res;


    bip.op1 = tmp;
}

void mul(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    bigMul();
   // printf("mul sp= %d\n",*stack_pointer);
    // Ausgabe
    // ObjRef tmp = bip.op1;
    // bip.op1 = bip.res;
    //printf("Result = ");
    //bigPrint(stdout);

    // bip.op1 = tmp;
    pushObjekt(stacks, stack_pointer, bip.res);


}

void divi(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);

    bigDiv(); // setzt bip.res

    pushObjekt(stacks, stack_pointer, bip.res);

    // Ausgabe
    ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    //printf("Result = ");
    //bigPrint(stdout);

    bip.op1 = tmp;
}

void mod(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);

    bigDiv(); // setzt bip.res

    pushObjekt(stacks, stack_pointer, bip.rem);

    // Ausgabe
    ObjRef tmp = bip.op1;
    bip.op1 = bip.rem;
    //printf("Result = ");
    //bigPrint(stdout);

    bip.op1 = tmp;
}


void pushg(StackSlot stacks[],int *stack_pointer,int *global_variable_pointer,ObjRef sda[],int n) {
    if (*global_variable_pointer < STACKITEMS) {
            pushObjekt(stacks,stack_pointer,sda[n]);

    } else {
        printf("pushg Fehler\n");
    }

}

void popg(StackSlot stacks[],int *stack_pointer,int *global_variable_pointer, ObjRef sda[],int n) {
    if (*global_variable_pointer < STACKITEMS) {

        sda[n]=popObjekt(stacks,stack_pointer);
        //printf(">>> popg: sda[%d] = %p\n", n, (void*)sda[n]);
        (*global_variable_pointer)++;
    }else {
        printf("popg Fehler\n");
    }

}

void asf(StackSlot stacks[],int *stack_pointer, int *frame_p,int n) {
    n=SIGN_EXTEND(n);


        pushNummer(stacks, stack_pointer, *frame_p);
        *frame_p = *stack_pointer;
    for (int i = 0; i < n; i++) {
        stacks[*stack_pointer + i].isObjRef = true;
        stacks[*stack_pointer + i].u.objRef = NULL;

    }
        *stack_pointer = *stack_pointer + n;

    //printf("ASF %d gemacht \n",n);
}

void rsf(StackSlot stacks[],int *stack_pointer, int *frame_p) {


    *stack_pointer= *frame_p;
    // printf("rsf = %d\n",*frame_p);
    *frame_p=popNummer(stacks,stack_pointer);



}

void pushl(StackSlot stacks[], int *stack_pointer, int *frame_p, int n) {
        n=SIGN_EXTEND(n);
    if (*frame_p + n >= *stack_pointer || *frame_p + n < 0) {
        printf("pushl problem n = %d\n",n);

        return;
    }


    pushObjekt(stacks, stack_pointer, stacks[*frame_p+n].u.objRef);
   // printf("pushl n = %d\n",n);


}

void popl(StackSlot stacks[], int *stack_pointer, int *frame_p, int n) {
    n=SIGN_EXTEND(n);
    if (*frame_p + n > *stack_pointer) {
        return;
    }

    ObjRef ergebnis=popObjekt(stacks, stack_pointer);
    stacks[*frame_p + n].isObjRef = true;
    stacks[*frame_p + n].u.objRef = ergebnis;
}

void eq(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
   // ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
//    bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis==0) {
       // printf("1");
        //*(int *)ergebnis->data=1;
        bigFromInt(1);
       // bigFromInt(*(int *)ergebnis->data);
        pushObjekt(stacks, stack_pointer, bip.res);
        //wfp=*stack_pointer;
    }else {
        //printf("0");
       // *(int *)ergebnis->data=0;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
       // wfp=*stack_pointer;
    }
}




void ne(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
   // ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
   // bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis!=0) {
        // printf("1");
       // *(int *)ergebnis->data=1;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(1);
        pushObjekt(stacks, stack_pointer, bip.res);
       //  wfp=*stack_pointer;
    }else {
        //printf("0");
       // *(int *)ergebnis->data=0;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
      //   wfp=*stack_pointer;
    }
}
void lt(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
    //ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
   // bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis<0) {
        // printf("1\n");
        //*(int *)ergebnis->data=1;
        bigFromInt(1);
        pushObjekt(stacks, stack_pointer, bip.res);
        // wfp=*stack_pointer;
    }else {
        //printf("0\n");
       // *(int *)ergebnis->data=0;
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
       //  wfp=*stack_pointer;
    }

}
void gt(StackSlot stacks[],int *stack_pointer) {

    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
   // ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
   // bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis>0) {
        // printf("1");
      //  *(int *)ergebnis->data=1;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(1);
        pushObjekt(stacks, stack_pointer, bip.res);
     //   printf("sp gt = %d\n",*stack_pointer);
        // wfp=*stack_pointer;
    }else {
        //printf("0");
        //*(int *)ergebnis->data=0;
        //bigFromInt(*(int *)ergebnis->data);
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
       //  wfp=*stack_pointer;
    }

}
void le(StackSlot stacks[],int *stack_pointer) {
    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
   // ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
   // bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis<=0) {
        // printf("1");
      //  *(int *)ergebnis->data=1;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(1);
        pushObjekt(stacks, stack_pointer, bip.res);
       //  wfp=*stack_pointer;
    }else {
        //printf("0");
        //*(int *)ergebnis->data=0;
        //bigFromInt(*(int *)ergebnis->data);
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
        // wfp=*stack_pointer;
    }

}
void ge(StackSlot stacks[],int *stack_pointer) {

    bip.op2 = popObjekt(stacks, stack_pointer);
    bip.op1 = popObjekt(stacks, stack_pointer);


    /*  ObjRef tmp = bip.op1;
      bip.op1 = bip.op2;
      bigPrint(stdout);
      printf("   Operand 2\n");
      bip.op1 = tmp;
  */
    //ObjRef ergebnis=newPrimObject(4);
    int eq_ergebnis = bigCmp();
    //printf("%d\n",eq_ergebnis);
    //bigFromInt(eq_ergebnis);
    /*ObjRef tmp = bip.op1;
    bip.op1 = bip.res;
    bigPrint(stdout);
    printf("\n");
    bip.op1 = tmp;
*/
    if(eq_ergebnis>=0) {
        // printf("1");
      //  *(int *)ergebnis->data=1;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(1);
        pushObjekt(stacks, stack_pointer, bip.res);
        // wfp=*stack_pointer;
    }else {
        //printf("0");
       // *(int *)ergebnis->data=0;
       // bigFromInt(*(int *)ergebnis->data);
        bigFromInt(0);
        pushObjekt(stacks, stack_pointer, bip.res);
       //  wfp=*stack_pointer;
    }

}

int brf(StackSlot stacks[],int *instruction_pointer,int x) {

    --*instruction_pointer;
    int value=*(int *)stacks[(*instruction_pointer)].u.objRef->data;
    if(value==0) {
    *counter=x;

        return 1;
    }

    return 0;
}

int Brt(StackSlot stacks[],int *instruction_pointer,int x) {
    --*instruction_pointer;
   // printf("counter = %d\n",*counter);
    int value=*(int *)stacks[(*instruction_pointer)].u.objRef->data;
    //printf("value = %d   counter = %d\n",value,*counter);
    if(value==1) {
        *counter=x;
      //  printf("counter = %d\n",*counter);
        return 1;
    }

    return 0;
}

void call(StackSlot stacks[],int *stack_pointer,int n) {
   // printf("n ist %d\n",n);
    n=SIGN_EXTEND(n);
    pushNummer(stacks,stack_pointer,*counter);
    *counter=n;
  //  printf("call gemacht %d\n",n);

}
void ret(StackSlot stacks[], int *counter,int *stack_pointer) {
    *counter = popNummer(stacks,stack_pointer);
   // printf("counter = %d\n",*stack_pointer);
}

void drop(StackSlot stacks[], int *stack_pointer, int n) {
    n=SIGN_EXTEND(n);
    if (*stack_pointer < n || n<=0) {
        return;
    }
    for (int i = 0; i < n; i++) {
        popObjekt(stacks, stack_pointer);
    }
}
int pushr(StackSlot stacks[],int *stack_pointer,ObjRef *rv) {
    pushObjekt(stacks,stack_pointer,*rv);
   // printf("rv = %d\n",*stack_pointer);
    return 0;
}

int popr(StackSlot stacks[],int *stack_pointer,ObjRef *rv) {
    *rv = newPrimObject(sizeof(unsigned int) + sizeof(int));

    if (!*rv) {
        printf("Konnte kein Speicher beim Addieren für Ergebnis erstellen");
        return 1;
    }
//    printf("sp popr= %d\n",*stack_pointer);
  *rv=popObjekt(stacks,stack_pointer);
    return 0;
}
void dup(StackSlot stacks[],int *stack_pointer) {
    pushObjekt(stacks,stack_pointer,stacks[*stack_pointer-1].u.objRef);
}


void new(StackSlot stacks[],int *stack_pointer, int n){
    //printf("new stack_pointer = %d\n", *stack_pointer);
    ObjRef record=newCompoundObjects(n);
    // printf("%08x\n",record->size);
    pushObjekt(stacks,stack_pointer,record);
}

void newa(StackSlot stacks[],int *stack_pointer) {
    bip.op1=popObjekt(stacks,stack_pointer);
   int value= bigToInt();
    //printf("newa stack_pointer = %d\n", *stack_pointer);
    ObjRef array=newCompoundObjects(value);
   //printf("size of array=%d\n",GET_SIZE(array));
    //printf("%08x\n",array->size);
    pushObjekt(stacks,stack_pointer,array);
}

void getf(StackSlot stacks[],int *stack_pointer,int stelle) {
    ObjRef record=popObjekt(stacks,stack_pointer);
    if(!IS_PRIM(record)) {
        pushObjekt(stacks,stack_pointer,GET_REFS(record)[stelle]);
    }
}

void putf(StackSlot stacks[],int *stack_pointer,int stelle) {
    ObjRef n=popObjekt(stacks,stack_pointer);
    ObjRef record=popObjekt(stacks,stack_pointer);
    if(!IS_PRIM(record)){
        GET_REFS(record)[stelle]=n;
    }
    //printf("%d\n",*(int *)GET_REFS(record)[stelle]);
}

void getfa(StackSlot stacks[],int *stack_pointer) {
    bip.op1=popObjekt(stacks,stack_pointer);
    ObjRef array=popObjekt(stacks,stack_pointer);
    if (IS_PRIM(array)) {
        fprintf(stderr, "getfa: Kein Array (nicht primitiv) %d\n",*counter);
        exit(1);
    }
    int index = bigToInt();

    if (index < 0 || index >= GET_SIZE(array)) {
        fprintf(stderr, "getfa: Index %d außerhalb des gültigen Bereichs (0..%d)\n", index, GET_SIZE(array) - 1);
        exit(1);
    }

    //printf("getfa: array[%d] = %p\n", index, (void*)GET_REFS(array)[index]);
    pushObjekt(stacks, stack_pointer, GET_REFS(array)[index]);

}


void putfa(StackSlot stacks[],int *stack_pointer) {
    ObjRef n=popObjekt(stacks,stack_pointer);
    bip.op1=popObjekt(stacks,stack_pointer);
    ObjRef array=popObjekt(stacks,stack_pointer);

    if (IS_PRIM(array)) {
        fprintf(stderr, "getfa: Kein Array %d\n",*counter);
        exit(1);
    }

    int index = bigToInt();

    if (index < 0 || index >= GET_SIZE(array)) {
        fprintf(stderr, "putfa: Index %d außerhalb des gültigen Bereichs (0..%d)\n", index, GET_SIZE(array) - 1);
        exit(1);
    }

    GET_REFS(array)[index] = n;
   // printf("putfa: array[%d] = %p (ObjRef n = %p)\n", index, (void*)GET_REFS(array)[index], (void*)n);
   // printf("array[%d]=%d   counter = %d\n",index,*(int *)GET_REFS(array)[index],*counter);
}

void getsz(StackSlot stacks[], int *stack_pointer) {
    ObjRef objekt=popObjekt(stacks,stack_pointer);
    //ObjRef ergebnis=newPrimObject(4);
    if(IS_PRIM(objekt)) {
    bigFromInt(-1);
    pushObjekt(stacks,stack_pointer,bip.res);
          // printf("prim getsz\n");
    }else {
        bigFromInt(GET_SIZE(objekt));
        pushObjekt(stacks,stack_pointer,bip.res);
           // printf("get getsz\n");
    }
//    printf("getsz\n");
}

void pushn(StackSlot stacks[],int *stack_pointer) {
    pushObjekt(stacks,stack_pointer,NULL);
}

void refeq(StackSlot stacks[],int *stack_pointer) {

    ObjRef y=popObjekt(stacks,stack_pointer);
    ObjRef x=popObjekt(stacks,stack_pointer);
    if(x==y) {
        bigFromInt(1);
        pushObjekt(stacks,stack_pointer,bip.res);
    }else {
        bigFromInt(0);
        pushObjekt(stacks,stack_pointer,bip.res);
    }
}

void refne(StackSlot stacks[],int *stack_pointer) {

    ObjRef y=popObjekt(stacks,stack_pointer);
    ObjRef x=popObjekt(stacks,stack_pointer);

    if(x!=y) {
        bigFromInt(1);
        pushObjekt(stacks,stack_pointer,bip.res);
    }else {
        bigFromInt(0);
         pushObjekt(stacks,stack_pointer,bip.res);
    }

}




StackSlot* stack_erstellen(int n) {
    StackSlot* stacks=malloc(N_BYTES(n));
    if (!stacks) {
        fprintf(stderr, "stack fehlgeschlagen\n");
        exit(1);
    }
    stackErstellt=true;
    //printf("OK Stack\n");
    return stacks;
}

unsigned char *heap_erstellen(int n) {

    unsigned char *heap=malloc(N_BYTES(n));
    if (!heap) {
        fprintf(stderr, "malloc fehlgeschlagen %d\n",n);
        exit(1);
    }
    HeapErstellt=true;
    //printf("OK HEAP\n");
    return heap;

}


int Ausgabe(unsigned int instruction,int *counter,int *stack_pointer,StackSlot stacks[]) {
   // int e;
    char f;
   //char g[2];
    int opcode=(instruction >> 24);
    int immediate_value = IMMEDIATE(instruction);



    switch (opcode) {
        case HALT:
            return 1;
        case PUSHC: {

                int value = SIGN_EXTEND(instruction & 0x00FFFFFF);

         // printf("PUSHC Value: %d (ASCII: %c) sp= %d\n ", value, (value >= 32 && value <= 126) ? (char)value : '.',*stack_pointer);

                bigFromInt(value);
                pushObjekt(stacks, stack_pointer, bip.res);
                break;


        }
        case ADD:
            if (*stack_pointer < 2) {
                // printf("ADD Zu wenige Zahlen im Stack\n");
                return 1;
            } else {
                add(stacks,stack_pointer);
                break;
            }
        case SUB:
            if (*stack_pointer < 2) {
              //  printf("SUB Zu wenige Zahlen im Stack\n");
                return 1;
            } else {
                sub(stacks,stack_pointer);
                break;
            }
        case MUL:
            if (*stack_pointer < 2) {
               // printf("MUL Zu wenige Zahlen im Stack\n");
                return 1;
            } else {
                mul(stacks,stack_pointer);
                break;
            }
        case DIV:
            if (*stack_pointer < 2) {
               // printf("DIV Zu wenige Zahlen im Stack\n");
                return 1;
            } else {
                divi(stacks,stack_pointer);
                break;
            }
        case MOD:
            if (*stack_pointer < 2) {
               // printf("MOD Zu wenige Zahlen im Stack\n");
                return 1;
            } else {
                mod(stacks,stack_pointer);
                break;
            }
        case RDINT:
        {
            bigRead(stdin);
            pushObjekt(stacks,stack_pointer,bip.res);
            break;
        }
        case WRINT: {
            bip.op1=popObjekt(stacks,stack_pointer);
            bigPrint(stdout);
            break;
        }
        case RDCHR:
        {

            scanf("%c",&f);
            //ObjRef neu=newPrimObject(1);
            //printf("%c\n",f);
            bigFromInt(f);
            pushObjekt(stacks,stack_pointer,bip.res);
            break;
        }

        case WRCHR: {

            bip.op1 = popObjekt(stacks, stack_pointer);

            //bigToInt();

      /*      ObjRef tmp = bip.op1;
            bip.op1 = bip.res;
        bigPrint(stdout);
            bip.op1=tmp;*/
            int value =bigToInt();
            //printf("Char = %d (ASCII: %c)", value, (char)value);
            printf("%c",(char)value);


            break;
        }


        case PUSHG:
            if (immediate_value >= n) {
           //     printf("pushg value Fehler %d\n", immediate_value);
                return 1;
            }

            pushg(stacks, stack_pointer, global_variable_pointer,sda,immediate_value);

            break;
        case POPG:
            if (immediate_value >= n) {
             //   printf("popg value Fehler %d\n", immediate_value);
                return 1;
            }
        popg(stacks,stack_pointer,global_variable_pointer,sda,immediate_value);
        break;
        case ASF:
            asf(stacks,stack_pointer,&frame_p,immediate_value);

        break;
        case RSF:

        rsf(stacks,stack_pointer,&frame_p);
        break;
        case PUSHL:

        pushl(stacks, stack_pointer, &frame_p, immediate_value);
        break;
        case POPL:

        popl(stacks,stack_pointer,&frame_p,immediate_value);
        break;

        case EQ:
            eq(stacks,stack_pointer);

        break;
        case NE:
            ne(stacks,stack_pointer);

            break;
        case LT:
            lt(stacks,stack_pointer);

            break;
        case LE:
            le(stacks,stack_pointer);

            break;
        case GT:
            gt(stacks,stack_pointer);

            break;
        case GE:
            ge(stacks,stack_pointer);
            break;
        case JMP:
            *counter=immediate_value;
           //  printf("JMP : %d\n",*counter);
            return 2;
        case BRF:
            if (brf(stacks, stack_pointer, immediate_value)) {
                return 2; // SPRUNG – kein counter++
            }
        break;
        case BRT:
            if (Brt(stacks, stack_pointer, immediate_value)) {
                return 2; // SPRUNG – kein counter++
            }
        break;
        case CALL:
            call(stacks,stack_pointer,immediate_value);
            return 2;
        case RET:
            ret(stacks,counter,stack_pointer);
            break;
        case DROP:
            drop(stacks,stack_pointer,immediate_value);
            break;
        case PUSHR:
            pushr(stacks,stack_pointer,&rv);
            break;
        case POPR:
            popr(stacks,stack_pointer,&rv);
            break;
        case DUP:
            dup(stacks,stack_pointer);
            break;
        case NEW:
            new(stacks,stack_pointer,immediate_value);
            break;
        case GETF:
            getf(stacks,stack_pointer,immediate_value);
            break;
        case PUTF:
            putf(stacks,stack_pointer,immediate_value);
            break;
        case NEWA:
            newa(stacks,stack_pointer);
            break;
        case GETFA:
            getfa(stacks,stack_pointer);
            break;
        case PUTFA:
            putfa(stacks,stack_pointer);
            break;
        case GETSZ:
            getsz(stacks,stack_pointer);
            break;
        case PUSHN:
            pushn(stacks,stack_pointer);
            break;
        case REFEQ:
            refeq(stacks,stack_pointer);
            break;
        case REFNE:
            refne(stacks,stack_pointer);
            break;
    }

    return 0;

}

int durchlaufen(unsigned int programm[]) {

    //int instruction_pointer=0;
    int sp;
    unsigned int instruction;
    //int stack[STACKITEMS];
    //printf("counter %d\n",*counter);
    for (sp = 0; ; sp++) {
        //printf("instruction %d\n",instruction);
        instruction = programm[*counter];
        *counter =*counter +1;

        int result = Ausgabe(instruction,counter,stack_pointer,stacks);
        if(result == 1) {
            break;
        }
    }
    return 0;
}

int durchlaufen_debug(unsigned int programm[],int sp) {

    int instruction_pointer=0;
    unsigned int instruction;
   // int stack[STACKITEMS];
    int original_sp=sp;
    for (sp = 0;sp<original_sp ; sp++) {
        // printf("debug sp=%d\n",sp );
        instruction = programm[*counter];
        int result = Ausgabe(instruction, counter, &instruction_pointer, stacks);
        if (result== 1) {
            break;
        }
        if(result== 0) {
            *counter+=1;
        }
        if(result==2) {
         //    printf("durchlaufen counter=%d\n",*counter);
        }



    }
    return 0;
}

int durchlaufen_step(unsigned int programm[],int sp) {

    int instruction_pointer=0;
    unsigned int instruction;
    //int stack[STACKITEMS];
    int original_sp=sp;
    for (sp = 0;sp<original_sp ; sp++) {
        // printf("debug sp=%d\n",sp );
        instruction = programm[*counter];
        *counter =*counter +1;
        Ausgabe(instruction,counter,&instruction_pointer,stacks);


    }
    return 1;
}

int printStack(unsigned int opc, int instruction_pointer) {
    int opcode = (opc >> 24);

    switch (opcode) {
        case HALT:
            printf("%04d:   halt\n", instruction_pointer);
            return 1;
        case PUSHC:
            printf("%04d:   pushc   %d\n", instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case ADD:
            printf("%04d:   add\n", instruction_pointer);
            break;
        case SUB:
            printf("%04d:   sub\n", instruction_pointer);
            break;
        case MUL:
            printf("%04d:   mul\n", instruction_pointer);
            break;
        case DIV:
            printf("%04d:   div\n", instruction_pointer);
            break;
        case MOD:
            printf("%04d:    mod\n", instruction_pointer);
            break;
        case RDINT:
            printf("%04d:   rdint\n", instruction_pointer);
            break;
        case WRINT:
            printf("%04d:   wrint\n", instruction_pointer);
            break;
        case RDCHR:
            printf("%04d:   rdchr\n", instruction_pointer);
            break;
        case WRCHR:
            printf("%04d:   wrchr\n", instruction_pointer);
            break;
        case PUSHG:
            printf("%04d:   pushg   %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case POPG:
            printf("%04d:   popg    %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case ASF:
            printf("%04d:   asf     %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case RSF:
            printf("%04d:   rsf     %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case PUSHL:
            printf("%04d:   pushl   %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case POPL:
            printf("%04d:   popl    %d\n", instruction_pointer,(int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case EQ:
            printf("%04d:   eq\n", instruction_pointer);
            break;
        case NE:
            printf("%04d:   ne\n", instruction_pointer);
            break;
        case LT:
            printf("%04d:   lt\n", instruction_pointer);
            break;
        case LE:
            printf("%04d:   le\n", instruction_pointer);
            break;
        case GT:
            printf("%04d:   gt\n", instruction_pointer);
            break;
        case GE:
            printf("%04d:   ge\n", instruction_pointer);
            break;
        case JMP:
            printf("%04d:   jmp     %d\n", instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case BRF:
            printf("%04d:   brf     %d\n", instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case BRT:
            printf("%04d:   brt     %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
            break;
        case CALL:
            printf("%04d:   call    %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        break;
        case RET:
            printf("%04d:   ret     %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        break;
        case DROP:
            printf("%04d:   drop    %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        break;
        case PUSHR:
            printf("%04d:   pushr   %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        break;
        case POPR:
            printf("%04d:   popr    %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        break;
        case DUP:
            printf("%04d:   dup     %d\n",instruction_pointer, (int) SIGN_EXTEND((opc & 0x00FFFFFF)));
        default:
            printf("nicht vorhandener opcode: 0x%02X\n", opcode);
        break;

    }
    return 0;
}



int startProgramm(unsigned int programm[],int sp) {
    for(int counter=0;sp!=counter;counter++) {
        if(printStack(programm[counter],counter)==1){
            return 1;
        }
    }
        return 0;

}





void *getPrimObjectDataPointer(void *obj) {
    ObjRef datei=obj;
    return datei->data;
}

void fatalError(char *msg) {
printf("%s\n",msg);
    exit(1);
}

    int prog1(void) {
    unsigned int programm1[]={
        (PUSHC << 24)| IMMEDIATE(3),
        (PUSHC << 24)| IMMEDIATE(4),
        (ADD << 24),
        (PUSHC << 24)| IMMEDIATE(10),
        (PUSHC << 24)| IMMEDIATE(6),
        (SUB << 24),
        (MUL << 24),
        (WRINT << 24),
        (PUSHC << 24)| IMMEDIATE(10),
        (WRCHR << 24),
        (HALT << 24)
     };
    startProgramm(programm1,sizeof(programm1));
    return durchlaufen(programm1);
}
    int prog2(void) {
        unsigned int programm2[]={
            (PUSHC << 24)| IMMEDIATE(-2),
            (RDINT << 24),
            (MUL << 24),
            (PUSHC << 24)| IMMEDIATE(3),
            (ADD << 24),
            (WRINT << 24),
            (PUSHC << 24)| IMMEDIATE((int) '\n'),
            (WRCHR << 24),
            (HALT << 24)
        };
         startProgramm(programm2,sizeof(programm2));
    return durchlaufen(programm2);

    }
    int prog3(void) {
        unsigned int programm3[]={
            (RDINT << 24),
            (WRINT << 24),
            (PUSHC << 24)| IMMEDIATE((int) '\n'),
            (WRCHR << 24),
            (HALT << 24)
        };
 startProgramm(programm3,sizeof(programm3));
    return durchlaufen(programm3);
    }

int binar(char *filename) {
    FILE *fp=fopen(filename,"rb");
    if(!fp){
        fprintf(stderr, "File konnte nicht geöffnet werden '%s'\n",filename);
        exit(1);
    }

    unsigned char bytes[4];

    if (fread(bytes, 1, 4, fp) != 4) {
        printf("Fehler bei Anzahl von Bytes \n");
        fclose(fp);
        return 1;
    }
   // for(int i=0;i<4;i++){printf("%c",bytes[i]);}
   // printf("\n");

    if(strncmp((char *)bytes,"NJBF",4)!=0) {
        printf("Falscher Header\n");
        fclose(fp);
        return 1;
    }
   // printf("Header: %s\n", bytes);

    unsigned char version[4];
    if(fread(version,1,4,fp)!=4) {
        printf("Fehler bei Bytes (Version)\n");
        fclose(fp);
        return 1;
    }
//for(int i=0;i<4;i++){printf(" %02X",version[i]);}
  //  printf("\n");

    unsigned int version_zwei[4]={VM_Version,0,0,0};
    if(memcmp(version,version_zwei,4) != 0) {
        printf("Falsche Version\n");
        for(int i=0;i<4;i++) {
            printf(" %02X",version[i]);
        }
        fclose(fp);
        return 1;
    }
    unsigned char instructions[4];
    if(fread(instructions,1,4,fp)!=4) {
        printf("Konnte instructions nicht lesen\n");
        fclose(fp);
        return 1;
    }

   // for(int i=0;i<4;i++){printf(" %02X",instructions[i]);}
    int befehlen=(instructions[3] << 24) | (instructions[2] << 16) | (instructions[1] << 8) | instructions[0];
   // printf("\n");
  //  printf("befehlen = %d\n",befehlen);

    unsigned char *speicher=malloc(befehlen*4);
    if (!speicher) {
        printf("Fehler bei speicher\n");
        fclose(fp);
        return 1;
    }


    unsigned char variablen[4];
    if(fread(variablen,1,4,fp)!=4) {
        printf("Fehler beim lesen der Variablen\n");
        free(speicher);
        fclose(fp);
        return 1;
    }

   // for(int i=0;i<4;i++){printf(" %02X",variablen[i]);}
    n = (variablen[3] << 24) | (variablen[2] << 16) | (variablen[1] << 8) | variablen[0];
   // printf("Anzahl_variablen = %d\n", n);

   // printf("\n");
   // printf("Anzahl_variablen = %d\n",n);

    rv=malloc(sizeof(ObjRef));

    sda_size=n;
   sda=malloc(sda_size*sizeof(ObjRef));
    memset(sda, 0, sda_size * sizeof(ObjRef));
    if (!sda) {
        printf("Konnte kein Speicher für Variablen herstellen\n");
        free(speicher);
        fclose(fp);
        return 1;
    }

   // for(int i=0;i<sda_size;i++){printf("pushg %p\n",(void *)sda[n]);}



    if (fread(speicher, sizeof(int), befehlen*4, fp) != (size_t)befehlen) {
        printf("Fehler befehle\n");
        free(speicher);
        free(sda);
        fclose(fp);
        return 1;
    }



    unsigned int *stack_zwei = malloc(befehlen* sizeof(unsigned int));
   // size_t stack_g=befehlen;
    if (!stack_zwei) {
        printf("Konnte kein Speicher für Stack_zwei herstellen\n");
        free(speicher);
        free(sda);
        fclose(fp);
        return 1;
    }

//    printf("stack_zwei = %d\n",(int)stack_g);

    int n = befehlen*4;
    for (int i = 0; i < n; i+=4) {
        int temp = speicher[i];
        int temp_2 = speicher[i+3];
        speicher[i] = temp_2;
        speicher[i + 3] = temp;

    }

    for (int i = 0; i < befehlen; i++) {

        unsigned int value = 0;
        value |= (speicher[i * 4] << 24);
        value |= (speicher[i * 4 + 2] << 16);
        value |= (speicher[i * 4 + 1] << 8);
        value |= speicher[i * 4 + 3];

        stack_zwei[i] = value;

        //printf( "%08X " ,stack_zwei[i]);
    }
//printf("\n");
    //int program_counter = 0;
    //stack_pointer= 0;
    frame_p = 0;
    stack_variable=0;


   // for(int i=0;i<befehlen*4;i++){printf("%02X",speicher[i]);}
    startProgramm(stack_zwei,*counter);
  /*  for(int i = 0; i < befehlen; i++) {
        printStack(stack_zwei[i], i);
    } */
    return durchlaufen(stack_zwei);


}

int debug(char *filename) {
    FILE *fp=fopen(filename,"rb");
    if(!fp){
        fprintf(stderr, "Konnte File nicht öffnen '%s'\n",filename);
        exit(1);
    }
    unsigned char bytes[4];

    if (fread(bytes, 1, 4, fp) != 4) {
        printf("Fehler bei Anzahl von Bytes \n");
        fclose(fp);
        return 0;
    }

    if(strncmp((char *)bytes,"NJBF",4)!=0) {
        printf("Falscher Header\n");
        fclose(fp);
        return 0;
    }

    unsigned char version[4];
    if(fread(version,1,4,fp)!=4) {
        printf("Fehler bei Bytes (Version)\n");
        fclose(fp);
        return 0;
    }
    unsigned char instructions[4];
    if(fread(instructions,1,4,fp)!=4) {
        printf("Konnte instructions nicht lesen\n");
        fclose(fp);
        return 0;
    }
    int befehlen = (instructions[3] << 24) | (instructions[2] << 16) | (instructions[1] << 8) | instructions[0];

    unsigned char *speicher=malloc(befehlen*4);
    if (!speicher) {
        printf("Konnte kein Speicher für Variablen herstellen\n");
        fclose(fp);
        return 0;
    }



    unsigned char variablen[4];
    if(fread(variablen, 1, 4, fp)!=4) {
        printf("Fehler beim lesen der Variablen\n");
        free(speicher);
        fclose(fp);
        return 0;
    }

    n = (variablen[3] << 24) | (variablen[2] << 16) | (variablen[1] << 8) | variablen[0];

    sda=malloc(n* sizeof(ObjRef));
    if (!sda) {
        printf("Konnte kein Speicher für Variablen herstellen\n");
        free(speicher);
        fclose(fp);
        return 0;
    }

    if (fread(speicher, sizeof(int), befehlen*4, fp) != (size_t)befehlen) {
        printf("Fehler befehle\n");
        free(speicher);
        free(sda);
        fclose(fp);
        return 0;
    }



    unsigned int *stack_zwei = malloc(befehlen* sizeof(unsigned int));
    if (!stack_zwei) {
        printf("Konnte kein Speicher für Stack_zwei herstellen\n");
        free(speicher);
        free(sda);
        fclose(fp);
        return 0;
    }



    int b = befehlen*4;
    for (int i = 0; i < b; i+=4) {
        int temp = speicher[i];
        int temp_2 = speicher[i+3];
        speicher[i] = temp_2;
        speicher[i + 3] = temp;

    }

    for (int i = 0; i < befehlen; i++) {

        unsigned int value = 0;
        value |= (speicher[i * 4] << 24);
        value |= (speicher[i * 4 + 2] << 16);
        value |= (speicher[i * 4 + 1] << 8);
        value |= speicher[i * 4 + 3];

        stack_zwei[i] = value;
    }


    printf("DEBUG: file '%s' loaded (code size = %d, data size = %d)\n",filename,befehlen,n);
    printf("Ninja Virtual Machine started\n");
    int backup_befehle=befehlen;
    int step_counter=0;

    while(1) {
        printStack(stack_zwei[step_counter],step_counter);
        printf("DEBUG: inspect, list, breakpoint, step, run, quit?\n");

        char eingabe[100];
        scanf("%s",eingabe);

        if(strcmp("i",eingabe)==0||strcmp("inspect",eingabe)==0) {
            printf("DEBUG [inspect]: stack, data?\n");
            scanf("%s",eingabe);
            if(strcmp(eingabe,"stack")==0 || strcmp(eingabe,"s")==0) {
                if(stack_pointer==NULL) {
                    printf("sp, fp   --->    %04d:  %s\n",*stack_pointer,"xxxx");
                }else {
                    printf("sp, fp   --->    %04d:  %d\n",*stack_pointer,*stack_pointer);
                }
            printf("                --- bottom of stack ---\n");
            }else if(strcmp(eingabe,"data")==0 || strcmp(eingabe,"d")==0) {
                for(int i=0;i<n;i++) {
                    printf("data[%04d]:     %d\n",i,*(int *)sda[i]->data);
                }
                printf("        --- end of data ---");
            }
        }else if(strcmp(eingabe, "l") == 0 || strcmp(eingabe, "list") == 0) {
            for(int i = 0; i < befehlen; i++) {
                printStack(stack_zwei[i], i);
            }
            printf("        --- end of code ---\n");
        }
        else if(strcmp("b",eingabe)==0||strcmp("breakpoint",eingabe)==0) {
            getchar();
            printf("DEBUG [breakpoint]: cleared\n"
            "DEBUG [breakpoint]: address to set, -1 to clear, <ret> for no change?\n");
            fgets(eingabe,sizeof(eingabe),stdin);
            eingabe[strcspn(eingabe, "\n")] = 0;
            //scanf("%s",eingabe);

            if(strcmp("-1",eingabe)==0) {
                befehlen=backup_befehle;
                printf("DEBUG [breakpoint]: now cleared\n");
            }else if(strcmp("",eingabe)==0) {
                return 0;
            }else {

                befehlen=atoi(eingabe);
                printf("DEBUG [breakpoint]: now set on %d\n",befehlen);
            }
        }else if(strcmp("s",eingabe)==0||strcmp("step",eingabe)==0) {
            durchlaufen_step(stack_zwei,step_counter);
            step_counter++;
        }else if(strcmp("r",eingabe)==0||strcmp("run",eingabe)==0) {
           //  startProgramm(stack_zwei,befehlen);
            step_counter=befehlen;
            durchlaufen_debug(stack_zwei,step_counter);
            printStack(stack_zwei[befehlen],step_counter);
            printf("\n");
        }else if(strcmp("q",eingabe)==0||strcmp("quit",eingabe)==0) {
            break;
        }
    }
    printf("Ninja Virtual Machine stopped\n");
    return 0;
}

    int main(int argc, char *argv[]) {


    char *end=strrchr(argv[1], '.');



         if(argc>1) {
             for(int i=1;i<argc;i++){
                 if(strcmp(argv[i],"--help")==0) {
                     printf("usage: ./njvm [options] <code file>"
                         "\nOptions:"
                         "\n--debug          start virtual machine in debug mode"
                            "\n--version        show version and exit"
                            "\n--help           show this help and exit\n");
                     exit(1);
                 }else if(strcmp(argv[i],"--version")==0) {
                     printf("Ninja Virtual Machine version %d (compiled Sep 23 2015, 10:36:52)\n",VM_Version);

                 }else if(strcmp(argv[i],"--debug")==0) {
                     if (argc < 3 || argv[2][0] == '\0') {
                         printf("Error: no code file specified\n");
                     }else {
                         debug(argv[i+1]);

                     }

                 }else if(strcmp(argv[i],"--stack")==0) {
                 if (i + 1 >= argc)  {
                         printf("Error: Keine Zahl für stack\n");
                     }else{

                         int n = atoi(argv[++i]);
                         stacks = stack_erstellen(n);
                         stackErstellt = true;
                     }
                 }

             else if(strcmp(argv[i],"--heap")==0) {
                 if (i + 1 >= argc)  {
                     printf("Error: no code file specified\n");
                 }else{

                     int n=atoi(argv[++i]);
                     heap= heap_erstellen(n);
                     haelfte = N_BYTES(n) / 2;
                     Ziel_heap=heap;
                     Quell_heap=heap+haelfte;
                     freizeiger=Ziel_heap;
                     // printf("freizeiger= %d\n",*(int *)freizeiger);
                 }

             }else if(strcmp(argv[i],"--gcpurge")==0) {
                 bool_gcpurge=true;
             }else if(strcmp(argv[i],"--gcstats")==0) {
                 gcstats();
             }
             else if(strcmp(argv[i],".bin")) {
                 printf("Ninja Virtual Machine started\n");
                 end=argv[i];
                 if (end == NULL) {
                     printf("Keine Dateiendung gefunden.\n");
                 }
                 if(stackErstellt==false) {
                     stacks= stack_erstellen(64);

                 }
                 if(!HeapErstellt) {
                     heap=heap_erstellen(8192);
                     haelfte = N_BYTES(8192) / 2;
                     Ziel_heap=heap;
                     Quell_heap=heap+haelfte;
                     freizeiger=Ziel_heap;
                     //printf("Heap wurde erstellt\n");
                 }

                 binar(argv[i]);
                 lebende_Objekte = 0;
                 lebende_Objekte_Bytes = 0;

                 unsigned char *temp = Ziel_heap;
                 Ziel_heap = Quell_heap;
                 Quell_heap = temp;
                 freizeiger = Ziel_heap;

                 relocateRoots();
                 scan();

                 if (bool_gcpurge) {
                     gcpurge();
                 }
                 printf("Ninja Virtual Machine stopped\n");
             }

             else if(strstr(argv[i],"--")==argv[i]) {
                 printf("unknown command line argument '%s' ,try './njvm --help'\n",argv[i]);
             }
             else {
                 printf("Error: cannot open code file '%s'\n",argv[i]);
             }
         }

        }


        return 0;

    }
