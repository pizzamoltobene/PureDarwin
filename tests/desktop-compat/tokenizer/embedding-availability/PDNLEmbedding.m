// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import "PDNLEmbedding.h"
static void unsupported(NSError **error) {
    if (error) *error = [NSError errorWithDomain:@"NLNaturalLanguageErrorDomain"
                                           code:1
                                       userInfo:@{NSLocalizedDescriptionKey:
        @"No compatible embedding model provider is installed."}];
}
@implementation PDNLEmbedding
+ (instancetype)wordEmbeddingForLanguage:(NSString *)language { (void)language; return nil; }
+ (instancetype)wordEmbeddingForLanguage:(NSString *)language revision:(NSUInteger)revision { (void)language; (void)revision; return nil; }
+ (instancetype)sentenceEmbeddingForLanguage:(NSString *)language { (void)language; return nil; }
+ (instancetype)sentenceEmbeddingForLanguage:(NSString *)language revision:(NSUInteger)revision { (void)language; (void)revision; return nil; }
+ (NSIndexSet *)supportedRevisionsForLanguage:(NSString *)language { (void)language; return [NSIndexSet indexSet]; }
+ (NSIndexSet *)supportedSentenceEmbeddingRevisionsForLanguage:(NSString *)language { (void)language; return [NSIndexSet indexSet]; }
+ (NSUInteger)currentRevisionForLanguage:(NSString *)language { (void)language; return 0; }
+ (NSUInteger)currentSentenceEmbeddingRevisionForLanguage:(NSString *)language { (void)language; return 0; }
+ (instancetype)embeddingWithContentsOfURL:(NSURL *)url error:(NSError **)error { (void)url; unsupported(error); return nil; }
+ (BOOL)writeEmbeddingForDictionary:(NSDictionary *)dictionary language:(NSString *)language revision:(NSUInteger)revision toURL:(NSURL *)url error:(NSError **)error {
    (void)dictionary; (void)language; (void)revision; (void)url; unsupported(error); return NO;
}
- (NSArray<NSNumber *> *)vectorForString:(NSString *)string { (void)string; return nil; }
@end
