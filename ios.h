// Minimal declarations for the Apple frameworks used by the add-on.
typedef _Bool BOOL;
typedef unsigned long U;
typedef struct {double x,y;} Point;
typedef struct {double w,h;} Size;
typedef struct {Point origin;Size size;} Rect;
#define nil ((id)0)
#define YES ((BOOL)1)
#define NO ((BOOL)0)
@class NSString,NSData,NSArray,NSDictionary,UIColor,UIView,UIImage,NSIndexPath;
__attribute__((objc_root_class)) @interface NSObject { Class isa; }
+(id)alloc; +(id)new; +(Class)class; -(id)init; -(BOOL)isKindOfClass:(Class)c;
-(void)performSelector:(SEL)action withObject:(id)obj afterDelay:(double)delay;
@end
@interface NSString:NSObject
-(NSString*)lowercaseString; -(NSString*)precomposedStringWithCanonicalMapping;
-(NSString*)stringByDeletingLastPathComponent; -(NSString*)stringByDeletingPathExtension;
-(NSString*)stringByReplacingOccurrencesOfString:(NSString*)a withString:(NSString*)b;
-(NSString*)substringToIndex:(U)i; -(unsigned short)characterAtIndex:(U)i;
-(NSString*)stringByTrimmingCharactersInSet:(id)set;
-(NSString*)uppercaseString; -(NSString*)substringFromIndex:(U)i;
-(long)localizedStandardCompare:(NSString*)s;
-(BOOL)localizedCaseInsensitiveContainsString:(NSString*)s;
-(NSArray*)componentsSeparatedByString:(NSString*)sep;
+(id)stringWithFormat:(NSString*)fmt,...;
+(id)stringWithContentsOfFile:(NSString*)path encoding:(U)enc error:(void*)err;
+(id)stringWithCharacters:(const unsigned short*)c length:(U)n;
-(id)initWithData:(NSData*)d encoding:(U)e;
-(NSData*)dataUsingEncoding:(U)e;
-(NSString*)stringByAppendingPathComponent:(NSString*)s;
-(NSString*)stringByResolvingSymlinksInPath;
-(NSString*)stringByAppendingString:(NSString*)s;
-(BOOL)isEqualToString:(NSString*)s;
-(BOOL)containsString:(NSString*)s; -(BOOL)hasPrefix:(NSString*)s; -(BOOL)hasSuffix:(NSString*)s;
-(int)intValue; -(NSString*)lastPathComponent; -(BOOL)writeToFile:(NSString*)path atomically:(BOOL)a encoding:(U)e error:(void*)err; -(const char*)UTF8String; -(U)length;
@end
@interface NSArray:NSObject
-(NSArray*)sortedArrayUsingSelector:(SEL)s; -(NSString*)componentsJoinedByString:(NSString*)separator;
-(BOOL)containsObject:(id)o;
+(id)arrayWithObjects:(const id[])a count:(U)n;
-(id)objectAtIndexedSubscript:(U)n; -(U)count;
@end
@interface NSMutableArray:NSArray
-(void)addObject:(id)obj;
-(void)sortUsingFunction:(long (*)(id,id,void*))compare context:(void*)ctx;
@end
@interface NSCache:NSObject
-(void)setCountLimit:(U)n; -(id)objectForKey:(id)key; -(void)setObject:(id)obj forKey:(id)key;
@end
@interface NSDictionary:NSObject
-(NSArray*)allKeys; -(U)count;
+(id)dictionaryWithObjects:(const id[])o forKeys:(const id[])k count:(U)n;
-(id)objectForKeyedSubscript:(id)key;
@end
@interface NSMutableDictionary:NSDictionary
-(void)removeObjectForKey:(id)key;
-(void)setObject:(id)value forKeyedSubscript:(id)key;
@end
@interface NSNumber:NSObject
-(U)unsignedLongValue; -(NSString*)stringValue;
+(id)numberWithDouble:(double)d; +(id)numberWithInt:(int)i; +(id)numberWithBool:(BOOL)b;
-(int)intValue; -(double)doubleValue; -(BOOL)boolValue;
@end
@interface NSData:NSObject
-(BOOL)writeToFile:(NSString*)path atomically:(BOOL)atomic;
-(BOOL)isEqualToData:(NSData*)data;
+(id)dataWithContentsOfFile:(NSString*)path options:(U)opts error:(void*)err;
+(id)dataWithContentsOfFile:(NSString*)file;
+(id)dataWithBytes:(const void*)data length:(U)n;
-(U)length; -(const void*)bytes; -(NSString*)base64EncodedStringWithOptions:(U)opt;
@end
@interface NSJSONSerialization:NSObject
+(id)JSONObjectWithData:(NSData*)data options:(U)opt error:(void*)error;
+(NSData*)dataWithJSONObject:(id)obj options:(U)o error:(void*)err;
@end
extern NSData *UIImagePNGRepresentation(UIImage *image);
@interface NSBundle:NSObject
+(NSBundle*)mainBundle; -(NSString*)bundlePath; -(NSString*)privateFrameworksPath;
@end
@interface NSTimer:NSObject
+(id)scheduledTimerWithTimeInterval:(double)t target:(id)target selector:(SEL)sel userInfo:(id)info repeats:(BOOL)b;
@end
typedef struct CGColor *CGColorRef;
@interface UIColor:NSObject
+(id)colorWithRed:(double)r green:(double)g blue:(double)b alpha:(double)a;
-(CGColorRef)CGColor;
@end
@interface CALayer:NSObject
-(void)setCornerRadius:(double)v;
-(void)setBorderWidth:(double)width;
-(void)setBorderColor:(CGColorRef)color;
@end
typedef struct {double a,b,c,d,tx,ty;} Affine;
@interface UILongPressGestureRecognizer:NSObject
-(id)initWithTarget:(id)target action:(SEL)action;
-(void)setMinimumPressDuration:(double)duration;
-(long)state; -(Point)locationInView:(UIView*)view;
@end
@interface UIView:NSObject
-(UIView*)hitTest:(Point)p withEvent:(id)event;
-(UIView*)viewWithTag:(long)n; -(void)setTag:(long)n; -(long)tag;
-(void)setContentMode:(long)mode; -(void)layoutIfNeeded;
-(BOOL)endEditing:(BOOL)force;
-(void)addGestureRecognizer:(UILongPressGestureRecognizer*)gesture;
-(void)setClipsToBounds:(BOOL)clip;
-(Rect)bounds; -(id)initWithFrame:(Rect)r; -(void)setCenter:(Point)p; -(void)setBounds:(Rect)r; -(void)setTransform:(Affine)t; -(void)setAlpha:(double)v; -(BOOL)isHidden; -(void)setFrame:(Rect)r; -(void)setAutoresizingMask:(U)mask;
-(void)setBackgroundColor:(UIColor*)color; -(CALayer*)layer;
-(void)setUserInteractionEnabled:(BOOL)b;
-(void)addSubview:(UIView*)v; -(void)bringSubviewToFront:(UIView*)v;
-(void)removeFromSuperview; -(UIView*)superview; -(void)setHidden:(BOOL)b;
@end
@class UILabel;
@interface UIButton:UIView
-(UILabel*)titleLabel;
+(UIButton*)buttonWithType:(long)t; -(void)setTitle:(NSString*)s forState:(U)state;
-(void)setTitleColor:(UIColor*)c forState:(U)s;
-(void)addTarget:(id)target action:(SEL)a forControlEvents:(U)evt;
@end
@interface UIApplication:NSObject
+(UIApplication*)sharedApplication; -(UIView*)keyWindow; -(long)applicationState;
@end
@interface AVAudioPlayer:NSObject
-(void)setDelegate:(id)delegate;
-(float)rate;
-(id)initWithData:(NSData*)d error:(void*)e; -(BOOL)play; -(void)pause; -(void)stop;
-(BOOL)prepareToPlay; -(double)currentTime; -(double)duration; -(BOOL)isPlaying;
-(void)setCurrentTime:(double)v; -(void)setEnableRate:(BOOL)b; -(void)setRate:(float)v;
@end
extern NSString *NSHomeDirectory(void);
extern void *dlopen(const char*,int),*dlsym(void*,const char*);
extern void *memcpy(void*,const void*,U);
extern int strcmp(const char*,const char*);




@interface UIFont:NSObject
+(id)systemFontOfSize:(double)size weight:(double)weight;
+(id)monospacedDigitSystemFontOfSize:(double)size weight:(double)weight;
@end
@interface UILabel:UIView
-(void)setLineBreakMode:(long)mode; -(void)setMinimumScaleFactor:(double)factor;
-(void)setText:(NSString*)text; -(void)setTextColor:(UIColor*)color; -(void)setFont:(UIFont*)font;
-(void)setTextAlignment:(long)v; -(void)setAdjustsFontSizeToFitWidth:(BOOL)v;
@end
@interface UIImage:NSObject
+(UIImage*)imageWithCGImage:(void*)image;
@end
@interface UIImageView:UIView
-(void)setImage:(UIImage*)image; -(UIImage*)image;
@end
@interface UISearchBar:UIView
-(void)setPlaceholder:(NSString*)s; -(void)setText:(NSString*)s; -(NSString*)text;
-(void)setDelegate:(id)d; -(void)setSearchBarStyle:(long)style;
-(void)setOverrideUserInterfaceStyle:(long)style; -(void)setAutocorrectionType:(long)mode;
-(void)setAutocapitalizationType:(long)mode; -(BOOL)resignFirstResponder;
@end
@interface NSIndexPath:NSObject
-(long)item; +(NSIndexPath*)indexPathForItem:(long)item inSection:(long)section;
@end
typedef struct {double top,left,bottom,right;} Insets;
@interface UICollectionViewFlowLayout:NSObject
-(void)setItemSize:(Size)size; -(void)setMinimumLineSpacing:(double)n;
-(void)setMinimumInteritemSpacing:(double)n; -(void)setSectionInset:(Insets)insets;
@end
@interface UICollectionViewCell:UIView
-(UIView*)contentView;
@end
@interface UICollectionView:UIView
-(void)setShowsVerticalScrollIndicator:(BOOL)shown;
-(id)initWithFrame:(Rect)rect collectionViewLayout:(UICollectionViewFlowLayout*)layout;
-(void)setDelegate:(id)d; -(void)setDataSource:(id)d;
-(void)registerClass:(Class)c forCellWithReuseIdentifier:(NSString*)s;
-(UICollectionViewCell*)dequeueReusableCellWithReuseIdentifier:(NSString*)s forIndexPath:(NSIndexPath*)p;
-(void)reloadData; -(NSArray*)visibleCells; -(void)setKeyboardDismissMode:(long)mode;
-(void)setContentOffset:(Point)p; -(Point)contentOffset; -(Size)contentSize;
-(void)setContentInsetAdjustmentBehavior:(long)b; -(void)setIndicatorStyle:(long)style;
-(void)deselectItemAtIndexPath:(NSIndexPath*)p animated:(BOOL)animate;
@end
extern NSString *const kCGImageSourceCreateThumbnailFromImageAlways;
extern NSString *const kCGImageSourceThumbnailMaxPixelSize;
extern NSString *const kCGImageSourceCreateThumbnailWithTransform;
extern NSString *const kCGImageSourceShouldCacheImmediately;
extern void *CGImageSourceCreateWithData(const void *data,const void *options);
extern void *CGImageSourceCreateThumbnailAtIndex(void *source,U index,const void *options);
extern void CFRelease(const void *object);
@interface UISlider:UIView
-(void)setMaximumTrackTintColor:(UIColor*)color; -(void)setThumbTintColor:(UIColor*)color;
-(void)setMinimumValue:(float)v; -(void)setMaximumValue:(float)v;
-(void)setValue:(float)v; -(float)value; -(void)setMinimumTrackTintColor:(UIColor*)c;
-(void)addTarget:(id)target action:(SEL)a forControlEvents:(U)evt; -(BOOL)isTracking;
@end
@interface NSRunLoop:NSObject
+(id)mainRunLoop;
@end
@interface UIScreen:NSObject
+(UIScreen*)mainScreen;
-(long)maximumFramesPerSecond;
@end
extern NSString *const NSRunLoopCommonModes;
@interface CADisplayLink:NSObject
+(CADisplayLink*)displayLinkWithTarget:(id)t selector:(SEL)s;
-(void)addToRunLoop:(NSRunLoop*)loop forMode:(NSString*)mode;
-(double)timestamp;
-(void)setPreferredFramesPerSecond:(long)n;
@end
extern void *calloc(U,U);
extern void free(void*);
extern void qsort(void*,U,U,int(*)(const void*,const void*));
extern double round(double);
extern double fabs(double);
#include "files.h"

