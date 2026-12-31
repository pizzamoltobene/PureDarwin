// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#import "PDNLTokenizer.h"
static NSArray *ranges(NSArray<NSDictionary *> *tokens) {
    NSMutableArray *out=[NSMutableArray array];
    for (NSDictionary *t in tokens) [out addObject:@[t[@"location"],t[@"length"]]];
    return out;
}
static NSDictionary *token(NSRange r, NSUInteger flags) {
    return @{@"location":@(r.location),@"length":@(r.length),@"attributes":@(flags)};
}
int main(void) { @autoreleasepool {
    NSData *input=[NSData dataWithContentsOfFile:@"reference.json"];
    NSError *error=nil;
    NSDictionary *reference=[NSJSONSerialization JSONObjectWithData:input options:0 error:&error];
    NSCAssert(reference && !error,@"Missing reference file");
    NSUInteger full=0,positions=0,query=0,stopChecks=0,indexChecks=0;
    for (NSDictionary *s in reference[@"samples"]) {
        PDNLTokenizer *t=[[PDNLTokenizer alloc] initWithUnit:[s[@"unit"] integerValue]];
        t.string=s[@"text"]; [t setLanguage:s[@"language"]];
        NSMutableArray *observed=[NSMutableArray array];
        [t enumerateTokensInRange:NSMakeRange(0,t.string.length) usingBlock:^(NSRange r, NSUInteger f, BOOL *stop){(void)stop;[observed addObject:token(r,f)];}];
        BOOL f=[observed isEqual:s[@"all"]],p=[ranges(observed) isEqual:ranges(s[@"all"])];
        full+=f;positions+=p;
        NSRange q=NSMakeRange([s[@"queryLocation"] unsignedIntegerValue],[s[@"queryLength"] unsignedIntegerValue]);
        NSMutableArray *queried=[NSMutableArray array];
        for(NSValue *v in [t tokensForRange:q]) [queried addObject:token(v.rangeValue,0)];
        BOOL qm=[ranges(queried) isEqual:ranges(s[@"intersecting"])];query+=qm;
        __block NSUInteger count=0;
        [t enumerateTokensInRange:NSMakeRange(0,t.string.length) usingBlock:^(NSRange r, NSUInteger flags, BOOL *stop){(void)r;(void)flags;count++;*stop=YES;}];
        NSCAssert(count==[s[@"stoppedAfterFirst"] unsignedIntegerValue],@"stop behavior mismatch"); stopChecks++;
        for (NSDictionary *one in observed) {
            NSRange r=NSMakeRange([one[@"location"] unsignedIntegerValue],[one[@"length"] unsignedIntegerValue]);
            if (!r.length) continue;
            NSCAssert(NSEqualRanges([t tokenRangeAtIndex:r.location],r),@"index does not round trip");indexChecks++;
        }
        if(!f || !qm) printf("DIFF %s unit %ld ranges=%d flags=%d query=%d\n",[s[@"name"] UTF8String],(long)t.unit,p,f,qm);
    }
    PDNLTokenizer *t=[[PDNLTokenizer alloc] initWithUnit:0]; t.string=@"a ! b";
    NSCAssert([t tokenRangeAtIndex:1].location==NSNotFound,@"space must not become a token");
    NSCAssert([t tokenRangeAtIndex:5].location==NSNotFound,@"end must not become a token");
    NSCAssert(NSEqualRanges([t tokenRangeForRange:NSMakeRange(0,5)],NSMakeRange(0,5)),@"union of tokens");
    BOOL caught=NO; @try{[t tokensForRange:NSMakeRange(NSUIntegerMax,1)];} @catch(NSException *e) {caught=[e.name isEqual:NSRangeException];} NSCAssert(caught,@"bad range must raise");
    printf("REFERENCE totals: %lu/24 full, %lu/24 ranges, %lu/24 query; PASS %lu stop checks, %lu index round trips, invalid range/union checks\n",(unsigned long)full,(unsigned long)positions,(unsigned long)query,(unsigned long)stopChecks,(unsigned long)indexChecks);
 } return 0; }
