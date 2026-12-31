// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import "PDNLTokenizer.h"
#include "PDTextBoundary.h"
#include <limits.h>
#include <unicode/uchar.h>
#include <unicode/utf16.h>

NSString * const PDNLLanguageEnglish = @"en";
typedef void (^PDNLTokenBlock)(NSRange, NSUInteger, BOOL *);
typedef struct { __unsafe_unretained PDNLTokenBlock block; PDTextUnit unit; const UChar *text; } PDNLContext;
static int emit_token(size_t start, size_t length, unsigned flags, void *opaque) {
    PDNLContext *context = opaque;
    BOOL stop = NO;
    // Native non-word tokens have no word-level attributes in reference tests.
    NSUInteger attributes = context->unit == PD_WORD ? flags : 0;
    if (context->unit == PD_WORD) {
        // Currency signs alone are not words; decimal separators are symbolic
        // within numeric words (validated with the native reference probe).
        int32_t cursor = (int32_t)start, end = (int32_t)(start + length);
        BOOL currencyOnly = length != 0, decimalSeparator = NO;
        while (cursor < end) {
            UChar32 cp;
            U16_NEXT(context->text, cursor, end, cp);
            if (u_charType(cp) != U_CURRENCY_SYMBOL) currencyOnly = NO;
            if (cp == '.' || cp == ',' || cp == 0x066B || cp == 0x066C)
                decimalSeparator = YES;
        }
        if (currencyOnly) return 0;
        if ((attributes & PD_NUMERIC) && decimalSeparator) attributes |= PD_SYMBOLIC;
        if (attributes & PD_EMOJI) attributes &= ~PD_SYMBOLIC;
    }
    context->block(NSMakeRange(start, length), attributes, &stop);
    return stop ? 1 : 0;
}
@implementation PDNLTokenizer {
    NSString *_language;
}
- (instancetype)initWithUnit:(NSInteger)unit {
    if (unit < PD_WORD || unit > PD_DOCUMENT) {
        [NSException raise:NSInvalidArgumentException format:@"Invalid token unit: %ld", (long)unit];
    }
    if ((self = [super init])) _unit = unit;
    return self;
}
- (void)setLanguage:(NSString *)language { _language = [language copy]; }
- (void)enumerateTokensInRange:(NSRange)range usingBlock:(void (NS_NOESCAPE ^)(NSRange, NSUInteger, BOOL *))block {
    if (!block) [NSException raise:NSInvalidArgumentException format:@"A token block is required"];
    NSString *text = [self.string copy];
    NSUInteger length = text.length;
    if (range.location > length || range.length > length - range.location) {
        [NSException raise:NSRangeException format:@"Token range %@ exceeds input length %lu", NSStringFromRange(range), (unsigned long)length];
    }
    if (!text) return;
    if (_unit == PD_DOCUMENT && length == 0) {
        BOOL stop = NO; block(NSMakeRange(0,0),0,&stop); return;
    }
    if (!range.length) return;
    if (length > INT32_MAX) [NSException raise:NSInvalidArgumentException format:@"Input exceeds ICU length limit"];
    // Paragraphs include delimiters, matching the documented Foundation range
    // semantics. CRLF grouping may differ from NLTokenizer on Apple platforms.
    if (_unit == PD_PARAGRAPH) {
        NSUInteger pos = 0;
        while (pos < length) {
            NSRange p = [text paragraphRangeForRange:NSMakeRange(pos, 1)];
            if (p.location > pos || p.length > length - p.location || NSMaxRange(p) <= pos)
                [NSException raise:NSInternalInconsistencyException format:@"Invalid paragraph boundary"];
            if (p.location < NSMaxRange(range) && NSMaxRange(p) > range.location) {
                BOOL stop = NO; block(p,0,&stop); if (stop) return;
            }
            pos = NSMaxRange(p);
        }
        return;
    }
    __attribute__((objc_precise_lifetime)) NSMutableData *data = [NSMutableData dataWithLength:length * sizeof(uint16_t)];
    [text getCharacters:data.mutableBytes range:NSMakeRange(0,length)];
    __attribute__((objc_precise_lifetime)) NSString *language = _language;
    PDNLContext context = {block, (PDTextUnit)_unit, data.bytes};
    int result = pd_enumerate_tokens(data.bytes, length, (PDTextUnit)_unit, range.location, range.length, language.UTF8String, emit_token, &context);
    if (result != PD_OK)
        [NSException raise:NSInternalInconsistencyException format:@"Text boundary implementation failed: %d", result];
}
- (NSArray<NSValue *> *)tokensForRange:(NSRange)range {
    NSMutableArray<NSValue *> *tokens = [NSMutableArray array];
    [self enumerateTokensInRange:range usingBlock:^(NSRange r, NSUInteger flags, BOOL *stop) {
        (void)flags; (void)stop; [tokens addObject:[NSValue valueWithRange:r]];
    }];
    return [tokens copy];
}
- (NSRange)tokenRangeAtIndex:(NSUInteger)index {
    NSUInteger length = self.string.length;
    if (index > length) [NSException raise:NSRangeException format:@"Token index exceeds input length"];
    if (index == length) return NSMakeRange(NSNotFound,0);
    __block NSRange found = NSMakeRange(NSNotFound,0);
    [self enumerateTokensInRange:NSMakeRange(index,1) usingBlock:^(NSRange r, NSUInteger flags, BOOL *stop) {
        (void)flags; found = r; *stop = YES;
    }];
    return found;
}
- (NSRange)tokenRangeForRange:(NSRange)range {
    if (!range.length) return [self tokenRangeAtIndex:range.location];
    __block NSRange covered = NSMakeRange(NSNotFound,0);
    [self enumerateTokensInRange:range usingBlock:^(NSRange r, NSUInteger flags, BOOL *stop) {
        (void)flags; (void)stop;
        covered = covered.location == NSNotFound ? r : NSUnionRange(covered,r);
    }];
    return covered;
}
@end
