#include <stdio.h>
#include <assert.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "DataTypes.h"
#include "Utilities.h"
#include "FileUtilities.h"
#include "Tokenizer.h"
#include "Parsing.h"
#include "Signature.h"
#include "Examine.h"
#include "Modify.h"
#include "List.h"
#include "ListStatistics.h"
#include "PrintTSTP.h"
#include "ParseTSTP.h"
#include "tptp4X.h"
//-------------------------------------------------------------------------------------------------
LISTNODE MakeBlankLine(void) {

    static ANNOTATEDFORMULA BlankLine = NULL;

//----Make it once only and reuse
    if (BlankLine == NULL) {
        BlankLine = NewAnnotatedFormula(blank_line);
    }

    return(NewListNode(BlankLine));
    
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakeReflexivity(SyntaxType Syntax,SIGNATURE Signature) {

    String Axiom;

    if (Syntax == tptp_fof) {
        sprintf(Axiom,"fof(reflexivity,axiom,\n    (! [X] : (X = X) )).");
    }
    if (Syntax == tptp_cnf) {
        sprintf(Axiom,"cnf(reflexivity,axiom,\n    ( X = X )).");
    }
//DEBUG printf("The string reflexivity is ==%s==\n",Axiom);
    return(ParseStringOfFormulae(Axiom,Signature,0,NULL));
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakeSymmetry(SyntaxType Syntax,SIGNATURE Signature) {

    String Axiom;

    if (Syntax == tptp_fof) {
        sprintf(Axiom,"fof(symmetry,axiom,\n    (! [X,Y] : ((X = Y) => (Y = X)))).");
    }
    if (Syntax == tptp_cnf) {
        sprintf(Axiom,"cnf(symmetry,axiom,\n    ((X != Y) | (Y = X))).");
    }
//DEBUG printf("The string symmetry is ==%s==\n",Axiom);
    return(ParseStringOfFormulae(Axiom,Signature,0,NULL));
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakeTransitivity(SyntaxType Syntax,SIGNATURE Signature) {

    String Axiom;

    if (Syntax == tptp_fof) {
        sprintf(Axiom,"fof(transitivity,axiom,\n    (! [X,Y,Z] : ( ((X = Y) & (Y = Z) ) => (X = Z)))).");
    }
    if (Syntax == tptp_cnf) {
        sprintf(Axiom,"cnf(transitivity,axiom,\n    ((X != Y) | (Y != Z) | (X = Z))).");
    }
//DEBUG printf("The string transitivity is ==%s==\n",Axiom);
    return(ParseStringOfFormulae(Axiom,Signature,0,NULL));
}
//-------------------------------------------------------------------------------------------------
//----Report and stop if an equality axiom will not fit in a SuperString
void EqualityAxiomTooLong(char * Symbol) {

    static String ErrorMessage;

    snprintf(ErrorMessage,sizeof(ErrorMessage),
"Symbol %.200s%s is too long to make its equality axioms",Symbol,strlen(Symbol) > 200 ? "..." : "");
    ReportError("InputError",ErrorMessage,1);
}
//-------------------------------------------------------------------------------------------------
//----Append to a SuperString, stopping if it will not fit
void AppendToSuperString(char * Buffer,char * Text,char * Symbol) {

    if (strlen(Buffer) + strlen(Text) >= SUPERSTRINGLENGTH) {
        EqualityAxiomTooLong(Symbol);
    }
    strcat(Buffer,Text);
}
//-------------------------------------------------------------------------------------------------
void MakeTermSubstitutionPair(char * Symbol,int Arity,int Position,
SuperString TermX,SuperString TermY,SuperString Variables) {

    String IndexString;
    int Index;

    if (snprintf(TermX,SUPERSTRINGLENGTH,"%s(",Symbol) >= SUPERSTRINGLENGTH) {
        EqualityAxiomTooLong(Symbol);
    }
    strcpy(TermY,TermX);
    strcpy(Variables,"");
    for (Index=1;Index <= Arity;Index++) {
        if (Index > 1) {
            AppendToSuperString(TermX,",",Symbol);
            AppendToSuperString(TermY,",",Symbol);
            AppendToSuperString(Variables,",",Symbol);
        }
        if (Index == Position) {
            AppendToSuperString(TermX,"X",Symbol);
            AppendToSuperString(TermY,"Y",Symbol);
            AppendToSuperString(Variables,"X,Y",Symbol);
        } else {
            snprintf(IndexString,sizeof(IndexString),"Z%d",Index);
            AppendToSuperString(TermX,IndexString,Symbol);
            AppendToSuperString(TermY,IndexString,Symbol);
            AppendToSuperString(Variables,IndexString,Symbol);
        }
    }
    AppendToSuperString(TermX,")",Symbol);
    AppendToSuperString(TermY,")",Symbol);

//DEBUG printf("pair %d of %d for %s are ==%s==%s==\n",Position,Arity,Symbol,TermX,TermY);
}
//-------------------------------------------------------------------------------------------------
//----Make the axiom name, without the symbol's quotes if it is single quoted
void MakeSubstitutionAxiomName(char * Symbol,int Position,SuperString AxiomName) {

    int Length;

    if (Symbol[0] != '\'') {
        Length = snprintf(AxiomName,SUPERSTRINGLENGTH,"%s_substitution_%d",Symbol,Position);
    } else {
//----Copy without trailing single quote
        Length = snprintf(AxiomName,SUPERSTRINGLENGTH,"%.*s_substitution_%d'",
(int)strlen(Symbol) - 1,Symbol,Position);
    }
    if (Length >= SUPERSTRINGLENGTH) {
        EqualityAxiomTooLong(Symbol);
    }
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakeFunctionSubstitution(char * Symbol,int Arity,int Position,SyntaxType Syntax,
SIGNATURE Signature) {

    SuperString Axiom;
    SuperString TermX,TermY,Variables;
    SuperString AxiomName;
    int Length;

    MakeTermSubstitutionPair(Symbol,Arity,Position,TermX,TermY,Variables);
    MakeSubstitutionAxiomName(Symbol,Position,AxiomName);

    Length = 0;
    if (Syntax == tptp_fof) {
        Length = snprintf(Axiom,sizeof(Axiom),
"fof(%s,axiom,\n    (! [%s] : ( (X = Y) => (%s = %s)))).",AxiomName,Variables,TermX,TermY);
    }
    if (Syntax == tptp_cnf) {
        Length = snprintf(Axiom,sizeof(Axiom),"cnf(%s,axiom,\n    ((X != Y) | (%s = %s))).",
AxiomName,TermX,TermY);
    }
    if (Length >= (int)sizeof(Axiom)) {
        EqualityAxiomTooLong(Symbol);
    }
//DEBUG printf("The string axiom is ==%s==\n",Axiom);

    return(ParseStringOfFormulae(Axiom,Signature,0,NULL));
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakePredicateSubstitution(char * Symbol,int Arity,int Position,
SyntaxType Syntax,SIGNATURE Signature) {

    SuperString Axiom;
    SuperString TermX,TermY,Variables;
    SuperString AxiomName;
    int Length;

    MakeTermSubstitutionPair(Symbol,Arity,Position,TermX,TermY,Variables);
    MakeSubstitutionAxiomName(Symbol,Position,AxiomName);

    Length = 0;
    if (Syntax == tptp_fof) {
        Length = snprintf(Axiom,sizeof(Axiom),
"fof(%s,axiom,\n    (![%s] : ( ((X = Y) & %s ) => %s))).",AxiomName,Variables,TermX,TermY);
    }
    if (Syntax == tptp_cnf) {
        Length = snprintf(Axiom,sizeof(Axiom),"cnf(%s,axiom,\n    ((X != Y) | ~%s | %s)).",
AxiomName,TermX,TermY);
    }
    if (Length >= (int)sizeof(Axiom)) {
        EqualityAxiomTooLong(Symbol);
    }
//DEBUG printf("The string axiom is ==%s==\n",Axiom);

    return(ParseStringOfFormulae(Axiom,Signature,0,NULL));

}
//-------------------------------------------------------------------------------------------------
void AppendNode(OptionsType Options,LISTNODE ** LastPointer,LISTNODE Node) {

    **LastPointer = Node;
    *LastPointer = &((**LastPointer)->Next);
//----Add blank line if keeping those
    if (Options.Pretty) {
        **LastPointer = MakeBlankLine();
        *LastPointer = &((**LastPointer)->Next);
    }
}
//-------------------------------------------------------------------------------------------------
LISTNODE MakeEqualityFormulae(OptionsType Options,char * SymbolUsage,char * Functors,
SyntaxType Syntax,SIGNATURE Signature,char * WhatEquality) {

    LISTNODE EqualityFormulae;
    LISTNODE * AddHere;
    char * Symbol;
    char * NextSymbol;
    char * Slash;
    int Arity;
    int Index;

    EqualityFormulae = NULL;
    AddHere = &EqualityFormulae;
//----Add a leading blank line if being pretty
    if (Options.Pretty && !Options.KeepNonLogicals) {
        *AddHere = MakeBlankLine();
        AddHere = &((*AddHere)->Next);
    }
    if (strchr(WhatEquality,'r') != NULL) {
        AppendNode(Options,&AddHere,MakeReflexivity(Syntax,Signature));
    }
    if (strchr(WhatEquality,'s') != NULL) {
        AppendNode(Options,&AddHere,MakeSymmetry(Syntax,Signature));
    }
    if (strchr(WhatEquality,'t') != NULL) {
        AppendNode(Options,&AddHere,MakeTransitivity(Syntax,Signature));
    }

    if (strchr(WhatEquality,'f') != NULL) {
        Symbol = strtok_r(Functors,"\n",&NextSymbol);
        while (Symbol != NULL) {
            // Search in the backward direction because Symbol name may also contain '/' characters
            Slash = strrchr(Symbol,'/');
            *Slash = '\0';
            Slash = strrchr(Symbol,'/');
            *Slash = '\0';
            Arity = atoi(Slash + 1);
            for (Index=1;Index <= Arity;Index++) {
//DEBUG printf("Making function substitution for %s position %d\n",Symbol,Index);
                AppendNode(Options,&AddHere,MakeFunctionSubstitution(Symbol,
Arity,Index,Syntax,Signature));
            }
            Symbol = strtok_r(NULL,"\n",&NextSymbol);
        }
        *Functors = '\0';
    }
    if (strchr(WhatEquality,'p') != NULL) {
        Symbol = strtok_r(SymbolUsage,"\n",&NextSymbol);
        while (Symbol != NULL) {
            // Search in the backward direction because Symbol name may also contain '/' characters
            Slash = strrchr(Symbol,'/');
            *Slash = '\0';
            Slash = strrchr(Symbol,'/');
            *Slash = '\0';
            Arity = atoi(Slash + 1);
            for (Index=1;Index <= Arity;Index++) {
                if (strcmp(Symbol,"$equal") && strcmp(Symbol,"=")) {
//DEBUG printf("Making predicate substitution for %s position %d\n",Symbol,Arity);
                    AppendNode(Options,&AddHere,MakePredicateSubstitution(
Symbol,Arity,Index,Syntax,Signature));
                }
            }
            Symbol = strtok_r(NULL,"\n",&NextSymbol);
        }
    }

    return(EqualityFormulae);
}
//-------------------------------------------------------------------------------------------------
LISTNODE AddEqualityAxioms(OptionsType Options,SIGNATURE Signature, int NumberOfFOF,
int NumberOfCNF) {

    LISTNODE EqualityFormulae;
    char * SymbolUsage;
    char * Functors;
    String AddEqualityPart;
    String WhatEquality;

//----Decide what equality axioms are wanted
    if (strstr(Options.Transformations,"add_equality") == NULL) {
        return(NULL);
    }

    strcpy(AddEqualityPart,strstr(Options.Transformations,"add_equality"));
    if (strchr(AddEqualityPart,'+') != NULL) {
        *(strchr(AddEqualityPart,'+')) = '\0';
    }
    if (strchr(Options.Transformations,':') !=  NULL) {
        strcpy(WhatEquality,strchr(AddEqualityPart,':')+1);
    } else {
        strcpy(WhatEquality,"rstfp");
    }

//----Find out what predicates and functors are used
    SymbolUsage = (char *)Malloc(sizeof(String));
    GetSignatureSymbolUsage(Signature,&SymbolUsage,&Functors);
//----Add equality only if equality predicate is present
    if (strstr(SymbolUsage,"=/2/") == NULL) {
        EqualityFormulae  = NULL;
    } else {
        if (NumberOfFOF > 0 && NumberOfCNF == 0) {
            EqualityFormulae = MakeEqualityFormulae(Options,SymbolUsage,
Functors,tptp_fof,Signature,WhatEquality);
        } else if (NumberOfFOF == 0 && NumberOfCNF > 0) {
            EqualityFormulae = MakeEqualityFormulae(Options,SymbolUsage,
Functors,tptp_cnf,Signature,WhatEquality);
        } else {
            fprintf(stderr, "ERROR: Cannot add equality for empty or mixed types\n");
            exit(EXIT_FAILURE);
        }
    }
    Free((void **)&SymbolUsage);
    return(EqualityFormulae);
}
//-------------------------------------------------------------------------------------------------
