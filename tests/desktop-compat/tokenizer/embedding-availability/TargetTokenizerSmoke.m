// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import <Foundation/Foundation.h>
#import "PDNLTokenizer.h"
#include "PDNLEmbedding.h"
#include <dlfcn.h>
#include <stdio.h>
// Explicit isolated dylib paths; no changes to system directories or app.
int main(int argc, const char **argv) { @autoreleasepool {
    if (argc != 3 && argc != 4) { fprintf(stderr,"usage: smoke <tokenizer-dylib> <class-name> [swift-overlay-dylib]\n"); return 2; }
    void *h=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if (!h) { fprintf(stderr,"tokenizer load: %s\n",dlerror()); return 3; }
    Class cls=NSClassFromString([NSString stringWithUTF8String:argv[2]]);
    if (!cls) { fprintf(stderr,"class not registered\n"); return 4; }
    PDNLTokenizer *t=[(id)[cls alloc] initWithUnit:0];
    t.string=@"Привет, world! 42";
    [t setLanguage:@"en"];
    NSArray *tokens=[t tokensForRange:NSMakeRange(0,t.string.length)];
    if (tokens.count!=3) { fprintf(stderr,"unexpected token count: %lu\n",(unsigned long)tokens.count); return 5; }
    NSArray *expected=@[@"Привет",@"world",@"42"];
    for (NSUInteger i=0;i<tokens.count;i++) if (![[t.string substringWithRange:[tokens[i] rangeValue]] isEqual:expected[i]]) {
      fprintf(stderr,"token mismatch\n"); return 6;
    }
    __block NSUInteger stopped=0;
    [t enumerateTokensInRange:NSMakeRange(0,t.string.length) usingBlock:^(NSRange r,NSUInteger a,BOOL *stop){(void)r;(void)a;stopped++;*stop=YES;}];
    if (stopped!=1) { fprintf(stderr,"stop mismatch\n"); return 7; }
    if ([t tokenRangeAtIndex:t.string.length].location!=NSNotFound) { fprintf(stderr,"end mismatch\n"); return 8; }
    printf("PASS: actual Objective-C tokenization, range handling, early-stop\n");
    NSString *name=[NSString stringWithUTF8String:argv[2]];
    const char *embeddingSymbol=[name isEqual:@"NLTokenizer"] ? "OBJC_CLASS_$_NLEmbedding" : "OBJC_CLASS_$_PDNLEmbedding";
    Class emb=(__bridge Class)dlsym(h,embeddingSymbol);
    if(!emb || emb!=NSClassFromString([name isEqual:@"NLTokenizer"]?@"NLEmbedding":@"PDNLEmbedding")) {
        fprintf(stderr,"embedding class not registered from candidate\n");return 11;
    }
    if([(id)emb wordEmbeddingForLanguage:@"en"] || [(id)emb sentenceEmbeddingForLanguage:@"ru"] ||
       [[(id)emb supportedRevisionsForLanguage:@"en"] count] ||
       [(id)emb currentSentenceEmbeddingRevisionForLanguage:@"ru"]!=0) {
        fputs("unexpected model availability\n",stderr);return 12;
    }
    NSError *error=nil;
    NSURL *missing=[NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]];
    if([(id)emb embeddingWithContentsOfURL:missing error:&error] || !error) {
        fputs("missing model must return error\n",stderr);return 13;
    }
    puts("PASS: candidate embedding availability reports no models, no fake vectors");
    if(argc==4) {
      void *swift=dlopen(argv[3],RTLD_NOW|RTLD_LOCAL);
      if(!swift) { fprintf(stderr,"overlay load: %s\n",dlerror()); return 9; }
      const char *symbols[]={"$sSo11NLTokenizerC15NaturalLanguageE15enumerateTokens2in5usingySnySS5IndexVG_SbAI_So0A10AttributesVtXEtF","$sSo11NLEmbeddingC15NaturalLanguageE6vector3forSaySdGSgSS_tF","_swift_FORCE_LOAD_$_swiftNaturalLanguage"};
      for(size_t i=0;i<sizeof(symbols)/sizeof(symbols[0]);i++) if(!dlsym(swift,symbols[i])) { fprintf(stderr,"missing overlay symbol: %s\n",symbols[i]);return 10; }
      puts("PASS: Swift overlay loads and all 3 symbols resolve; embedding vector generation not available");
    }
    return 0;
} }
