// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import <Foundation/Foundation.h>
NS_ASSUME_NONNULL_BEGIN
#ifdef PD_NL_TARGET_NAMES
#define PDNLEmbedding NLEmbedding
#endif
// Availability-only implementation for installations without embedding models.
// It deliberately does not advertise any revision or produce synthetic vectors.
@interface PDNLEmbedding : NSObject
+ (nullable instancetype)wordEmbeddingForLanguage:(NSString *)language;
+ (nullable instancetype)wordEmbeddingForLanguage:(NSString *)language revision:(NSUInteger)revision;
+ (nullable instancetype)sentenceEmbeddingForLanguage:(NSString *)language;
+ (nullable instancetype)sentenceEmbeddingForLanguage:(NSString *)language revision:(NSUInteger)revision;
+ (NSIndexSet *)supportedRevisionsForLanguage:(NSString *)language;
+ (NSIndexSet *)supportedSentenceEmbeddingRevisionsForLanguage:(NSString *)language;
+ (NSUInteger)currentRevisionForLanguage:(NSString *)language;
+ (NSUInteger)currentSentenceEmbeddingRevisionForLanguage:(NSString *)language;
+ (nullable instancetype)embeddingWithContentsOfURL:(NSURL *)url error:(NSError * _Nullable * _Nullable)error;
+ (BOOL)writeEmbeddingForDictionary:(NSDictionary<NSString *,NSArray<NSNumber *> *> *)dictionary language:(nullable NSString *)language revision:(NSUInteger)revision toURL:(NSURL *)url error:(NSError * _Nullable * _Nullable)error;
- (nullable NSArray<NSNumber *> *)vectorForString:(NSString *)string;
@end
NS_ASSUME_NONNULL_END
