# GitSwitch

ابزار خط فرمان برای جابه‌جایی بین چند اکانت گیت‌هاب و کامیت با هرکدام، از طریق یک منوی انتخابی.

## پیش‌نیازها

- نصب بودن Git و در دسترس بودن آن در `PATH`
- کامپایلر با پشتیبانی C++17

## کامپایل

با g++:

```bash
g++ -std=c++17 -O2 -o gitswitch gitswitch.cpp
```

با Visual Studio (در Developer Command Prompt):

```bash
cl /std:c++17 /EHsc /utf-8 gitswitch.cpp
```

برای اجرا از هر پوشه‌ای، فایل اجرایی را در یکی از مسیرهای `PATH` قرار دهید.

## اجرا

داخل پوشه پروژه (ریپوی git) این دستور را بزنید:

```bash
gitswitch
```

کلیدها:

| کلید | کار |
|---|---|
| `↑` / `↓` یا `k` / `j` | حرکت در منو |
| `Enter` | انتخاب |
| `q` یا `Esc` | بازگشت یا خروج |

## گزینه‌های منو

| گزینه | توضیح |
|---|---|
| `Commit with an account` | انتخاب اکانت، stage، کامیت و در صورت تمایل push |
| `Switch account` | تغییر اکانت برای همین ریپو یا به‌صورت Global |
| `Add account` | افزودن اکانت جدید |
| `Remove account` | حذف اکانت از فهرست |
| `Show current identity` | نمایش اسم و ایمیل فعال |
| `Exit` | خروج |

## افزودن اکانت

| فیلد | توضیح |
|---|---|
| `Label` | اسم دلخواه، مثل `personal` یا `uni` (الزامی) |
| `Commit author name` | اسم نویسنده کامیت (الزامی) |
| `GitHub email` | ایمیل ثبت‌شده در آن اکانت (الزامی) |
| `GitHub username` | نام کاربری گیت‌هاب |
| `SSH private key path` | مسیر کلید خصوصی؛ برای HTTPS خالی بگذارید |

## اتصال با SSH

برای هر اکانت یک کلید جدا بسازید:

```bash
ssh-keygen -t ed25519 -C "you@example.com" -f ~/.ssh/id_uni
```

محتوای فایل `id_uni.pub` را در همان اکانت گیت‌هاب، بخش **Settings → SSH and GPG keys** اضافه کنید. آدرس remote باید از نوع SSH باشد:

```bash
git remote set-url origin git@github.com:USERNAME/REPO.git
```

## اتصال با HTTPS

برنامه نام کاربری را برای Git Credential Manager تنظیم می‌کند. این ابزار همراه Git for Windows قابل نصب است. در اولین push ممکن است لازم باشد لاگین کنید.

## محل ذخیره اطلاعات

| اطلاعات | محل |
|---|---|
| فهرست اکانت‌ها | `.gitswitch_accounts` در پوشه home |
| اکانت فعال یک ریپو | `.git/config` در همان پروژه |
| اکانت Global | `.gitconfig` در پوشه home |

برنامه هیچ رمز یا توکنی ذخیره نمی‌کند.

## رفع مشکل

- **`git was not found in PATH`:** گیت را نصب کنید و ترمینال را دوباره باز کنید.
- **خطای `403` یا `Permission denied` موقع push:** روش اتصال و آدرس remote را بررسی کنید. دستور `git remote -v` آدرس فعلی را نشان می‌دهد.
- **push شاخه جدید انجام نمی‌شود:** از `git push -u origin <branch>` استفاده کنید.

## نکات

- حذف اکانت از فهرست، تنظیماتی را که قبلاً در ریپوها نوشته شده پاک نمی‌کند.
- گزینه stage با پاسخ `y` همه تغییرات را اضافه می‌کند. قبل از تأیید، لیست فایل‌ها را بررسی کنید.
