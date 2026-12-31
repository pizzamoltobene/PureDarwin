// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import "PDNLEmbedding.h"
#import <NaturalLanguage/NaturalLanguage.h>
int main(void) { @autoreleasepool {
    NSUInteger checks=0;
    for (NSString *lang in @[@"en",@"ru",@"zz",@"x-puredarwin-test"]) {
        NSCAssert(![PDNLEmbedding wordEmbeddingForLanguage:lang],@"word unavailable");
        NSCAssert(![PDNLEmbedding wordEmbeddingForLanguage:lang revision:1],@"word revision unavailable");
        NSCAssert(![PDNLEmbedding sentenceEmbeddingForLanguage:lang],@"sentence unavailable");
        NSCAssert(![PDNLEmbedding sentenceEmbeddingForLanguage:lang revision:1],@"sentence revision unavailable");
        NSCAssert([PDNLEmbedding supportedRevisionsForLanguage:lang].count==0,@"no advertised word revisions");
        NSCAssert([PDNLEmbedding supportedSentenceEmbeddingRevisionsForLanguage:lang].count==0,@"no advertised sentence revisions");
        NSCAssert([PDNLEmbedding currentRevisionForLanguage:lang]==0,@"no word model");
        NSCAssert([PDNLEmbedding currentSentenceEmbeddingRevisionForLanguage:lang]==0,@"no sentence model");
        checks+=8;
    }
    NSString *unknown=@"x-puredarwin-test";
    NSCAssert(![NLEmbedding wordEmbeddingForLanguage:unknown] && ![NLEmbedding sentenceEmbeddingForLanguage:unknown],@"native unavailable model behavior");
    NSCAssert([NLEmbedding supportedRevisionsForLanguage:unknown].count==0 && [NLEmbedding currentRevisionForLanguage:unknown]==0,@"native absent revisions");
    checks+=2;
    NSURL *missing=[NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]];
    NSError *nativeError=nil,*e=nil;
    NSCAssert(![NLEmbedding embeddingWithContentsOfURL:missing error:&nativeError] && nativeError,@"native missing model");
    NSCAssert(![PDNLEmbedding embeddingWithContentsOfURL:missing error:&e] && [e.domain isEqual:nativeError.domain] && e.code==nativeError.code,@"candidate missing model");
    e=nil;
    NSCAssert(![PDNLEmbedding writeEmbeddingForDictionary:@{@"test":@[@1.0]} language:@"en" revision:1 toURL:missing error:&e] && e,@"unsupported write");
    NSCAssert(![[NSFileManager defaultManager] fileExistsAtPath:missing.path],@"no output file");
    NSCAssert(![PDNLEmbedding embeddingWithContentsOfURL:missing error:NULL],@"optional error pointer");
    checks+=5;
    printf("PASS %lu unavailable-model checks; no vector generation, no file modification\n",(unsigned long)checks);
} return 0;}
