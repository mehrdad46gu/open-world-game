# خط لولهٔ انیمیشن الیان

## هدف این مرحله
کلاس بومی \`UQuietAtlasAnimInstance\` داده‌های واقعی حرکت و وضعیت دو دست شخصیت را در هر فریم آماده می‌کند. این کلاس به اسکلت یا فایل انیمیشن خاصی وابسته نیست؛ بنابراین می‌توان مدل نهایی الیان را بعداً بدون بازنویسی منطق حرکت به آن متصل کرد.

## داده‌های در دسترس در Animation Blueprint
- حرکت: \`GroundSpeed\`، \`VerticalSpeed\`، \`Direction\`، \`AccelerationAmount\`
- وضعیت: \`bShouldMove\`، \`bHasMovementInput\`، \`bIsFalling\`، \`bIsAscending\`، \`bIsDescending\`، \`bIsCrouched\`، \`bIsSprinting\`، \`bIsOnGround\`
- دوربین/هدف‌گیری: \`AimYaw\` و \`AimPitch\`
- استقامت: \`StaminaFraction\` در بازهٔ صفر تا یک
- دست‌ها: مقدار عملکرد، سطح وضعیت و امکان استفادهٔ مستقل از دست چپ و راست

## اتصال در Unreal Editor
1. مدل Skeletal Mesh الیان را وارد پروژه کنید و Skeleton آن را بررسی کنید.
2. از مسیر Content Browser یک Animation Blueprint بسازید و همین Skeleton را انتخاب کنید.
3. کلاس والد Animation Blueprint را روی \`UQuietAtlasAnimInstance\` قرار دهید.
4. در Anim Graph یک State Machine برای Idle، حرکت زمینی، خم‌شدن و حالت هوایی بسازید.
5. برای حرکت زمینی، Blend Space را با \`GroundSpeed\` و در صورت نیاز \`Direction\` تغذیه کنید.
6. وضعیت \`bIsCrouched\`، \`bIsSprinting\` و \`bIsFalling\` را برای انتقال میان حالت‌ها به کار ببرید.
7. برای ژست دست‌ها، از \`LeftHandCondition\` و \`RightHandCondition\` یا مقدارهای عملکردشان استفاده کنید؛ وضعیت یک دست نباید ژست دست دیگر را تغییر دهد.
8. Animation Blueprint ساخته‌شده را در جزئیات Skeletal Mesh شخصیت به‌عنوان Anim Class انتخاب کنید.

## قراردادهای مهم
- \`Direction\` بر حسب درجه و در بازهٔ تقریبی ۱۸۰- تا ۱۸۰+ است.
- \`StaminaFraction\` و مقدار عملکرد دست‌ها در بازهٔ صفر تا یک هستند.
- \`Limited\` به معنی غیرقابل‌استفاده بودن دست نیست؛ فقط سطح عملکرد آن کاهش یافته است.
- نبودن Component وضعیت دست‌ها به‌صورت پیش‌فرض به معنی هر دو دست سالم است.
- این پیاده‌سازی دادهٔ انیمیشن را فراهم می‌کند؛ خودِ ریگ، مدل، Blend Space، Animation Sequence و Animation Blueprint هنوز باید در Editor ساخته و متصل شوند.

## اعتبارسنجی
بررسی ایستای کد کافی نیست. پس از در دسترس بودن Unreal Engine 5.9 باید UHT و کامپایل C++ اجرا شوند، سپس Animation Blueprint ساخته شود و داده‌ها هنگام راه‌رفتن، دویدن، خم‌شدن، پرش و تغییر وضعیت جداگانهٔ هر دست بررسی شوند.
