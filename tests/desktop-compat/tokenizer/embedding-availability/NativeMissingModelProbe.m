#import <Foundation/Foundation.h>
#import <NaturalLanguage/NaturalLanguage.h>
int main(void) { @autoreleasepool {
  for (NSString *lang in @[@"und",@"zz",@"x-puredarwin-test"]) {
    @try {
      printf("%s word=%s wordrev=%s sentence=%s sentrev=%s\n",lang.UTF8String,
        [NLEmbedding wordEmbeddingForLanguage:lang]?"present":"nil",
        [NLEmbedding wordEmbeddingForLanguage:lang revision:1]?"present":"nil",
        [NLEmbedding sentenceEmbeddingForLanguage:lang]?"present":"nil",
        [NLEmbedding sentenceEmbeddingForLanguage:lang revision:1]?"present":"nil");
      printf("revision counts: %lu / %lu current: %lu / %lu\n",
        (unsigned long)[NLEmbedding supportedRevisionsForLanguage:lang].count,
        (unsigned long)[NLEmbedding supportedSentenceEmbeddingRevisionsForLanguage:lang].count,
        (unsigned long)[NLEmbedding currentRevisionForLanguage:lang],
        (unsigned long)[NLEmbedding currentSentenceEmbeddingRevisionForLanguage:lang]);
    } @catch (NSException *e) { printf("exception: %s\n", e.name.UTF8String); }
  }
  NSError *e=nil; id embedding=[NLEmbedding embeddingWithContentsOfURL:[NSURL fileURLWithPath:@"/nonexistent/pd-embedding-test"] error:&e];
  printf("missing file: %s error=%s/%ld\n",embedding?"present":"nil",e.domain.UTF8String,(long)e.code);
}return 0;}
