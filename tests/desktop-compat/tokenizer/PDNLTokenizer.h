// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import <Foundation/Foundation.h>
NS_ASSUME_NONNULL_BEGIN
// Build the prefixed class for differential tests on Mac; the unprefixed target
// exports the documented NaturalLanguage class only when explicitly selected.
#ifdef PD_NL_TARGET_NAMES
#define PDNLTokenizer NLTokenizer
#define PDNLLanguageEnglish NLLanguageEnglish
#endif
extern NSString * const PDNLLanguageEnglish;
@interface PDNLTokenizer : NSObject
- (instancetype)initWithUnit:(NSInteger)unit NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
@property (readonly, nonatomic) NSInteger unit;
@property (nullable, strong, nonatomic) NSString *string;
- (void)setLanguage:(NSString *)language;
- (void)enumerateTokensInRange:(NSRange)range usingBlock:(void (NS_NOESCAPE ^)(NSRange tokenRange, NSUInteger attributes, BOOL *stop))block;
- (NSArray<NSValue *> *)tokensForRange:(NSRange)range;
- (NSRange)tokenRangeAtIndex:(NSUInteger)index;
- (NSRange)tokenRangeForRange:(NSRange)range;
@end
NS_ASSUME_NONNULL_END
