#pragma once

#include <cstddef>

namespace Core::Lexicon {

// Frequency-ordered Russian vocabulary (most common words first for predictive ranking).
inline constexpr const wchar_t* const kRussianFreqWords[] = {
    // High-frequency pronouns, conjunctions, prepositions, particles, verbs
    L"что", L"как", L"это", L"так", L"все", L"всё", L"она", L"его", L"они", L"для",
    L"или", L"если", L"уже", L"еще", L"ещё", L"когда", L"только", L"меня", L"тебя", L"тебе",
    L"мне", L"нас", L"вас", L"нам", L"вам", L"них", L"него", L"нее", L"неё", L"ним",
    L"этот", L"эта", L"это", L"эти", L"этого", L"этой", L"этом", L"этим", L"этих", L"такой",
    L"такая", L"такое", L"такие", L"тоже", L"чтобы", L"потому", L"потом", L"очень", L"здесь", L"тут",
    L"там", L"где", L"куда", L"откуда", L"почему", L"зачем", L"всегда", L"никогда", L"иногда", L"часто",
    L"редко", L"быстро", L"долго", L"скоро", L"сейчас", L"теперь", L"сегодня", L"завтра", L"вчера", L"утром",
    L"днем", L"вечером", L"ночью", L"вместе", L"рядом", L"около", L"после", L"перед", L"через", L"между",
    L"среди", L"вокруг", L"против", L"вместо", L"кроме", L"хотя", L"даже", L"ведь", L"разве", L"неужели",
    L"конечно", L"наверное", L"кажется", L"может", L"можно", L"нужно", L"надо", L"нельзя", L"должен", L"должна",
    L"быть", L"есть", L"было", L"будет", L"будут", L"будем", L"буду", L"стал", L"стала", L"стало",
    L"могу", L"можешь", L"можем", L"могут", L"хочу", L"хочешь", L"хочет", L"хотим", L"хотят", L"хотел",
    L"знаю", L"знаешь", L"знает", L"знаем", L"знают", L"знал", L"думаю", L"думаешь", L"думает", L"думал",
    L"делаю", L"делаешь", L"делает", L"делаем", L"делают", L"делать", L"сделать", L"сделал", L"сделаю", L"сделаем",
    L"говорю", L"говоришь", L"говорит", L"говорим", L"говорят", L"говорить", L"сказал", L"сказала", L"сказать", L"скажу",
    L"вижу", L"видишь", L"видит", L"видеть", L"видел", L"смотрю", L"смотри", L"смотреть", L"посмотри", L"посмотреть",
    L"пишу", L"пишет", L"писать", L"написать", L"написал", L"читаю", L"читает", L"читать", L"прочитать", L"прочитал",
    L"работаю", L"работает", L"работают", L"работать", L"поработать", L"работал", L"работа", L"работы", L"работе", L"работу",
    L"иду", L"идет", L"идёт", L"идут", L"идти", L"пойти", L"пошел", L"пошёл", L"прийти", L"пришел",
    L"привет", L"приветствую", L"здравствуйте", L"здравствуй", L"добрый", L"доброе", L"добрая", L"спасибо", L"благодарю", L"пожалуйста",
    L"извини", L"извините", L"прости", L"простите", L"хорошо", L"отлично", L"прекрасно", L"замечательно", L"нормально", L"плохо",
    L"ладно", L"понятно", L"ясно", L"точно", L"верно", L"правда", L"конечно", L"разумеется", L"обязательно", L"возможно",
    L"вероятно", L"похоже", L"кстати", L"вообще", L"просто", L"прямо", L"совсем", L"почти", L"примерно", L"именно",

    // Everyday nouns & adjectives
    L"человек", L"люди", L"людей", L"людям", L"друг", L"друзья", L"друзей", L"семья", L"дом", L"дома",
    L"квартира", L"комната", L"улица", L"город", L"города", L"страна", L"мир", L"время", L"времени", L"день",
    L"дня", L"дней", L"неделя", L"недели", L"месяц", L"месяца", L"год", L"года", L"лет", L"час",
    L"часа", L"часов", L"минута", L"минуты", L"минут", L"секунда", L"секунды", L"момент", L"случай", L"дело",
    L"дела", L"вопрос", L"вопросы", L"ответ", L"ответы", L"причина", L"результат", L"цель", L"план", L"планы",
    L"идея", L"идеи", L"мысль", L"мысли", L"слово", L"слова", L"текст", L"текста", L"строка", L"строки",
    L"буква", L"буквы", L"число", L"номер", L"дата", L"место", L"часть", L"сторона", L"конец", L"начало",
    L"середина", L"уровень", L"качество", L"способ", L"метод", L"пример", L"правило", L"правила", L"условие", L"условия",
    L"задача", L"задачи", L"проблема", L"проблемы", L"решение", L"решения", L"вариант", L"варианты", L"выбор", L"список",
    L"порядок", L"ситуация", L"история", L"новость", L"новости", L"событие", L"встреча", L"звонок", L"сообщение", L"письмо",
    L"документ", L"документы", L"книга", L"книги", L"страница", L"раздел", L"пункт", L"таблица", L"график", L"схема",
    L"деньги", L"цена", L"стоимость", L"сумма", L"скидка", L"заказ", L"товар", L"услуга", L"покупка", L"оплата",
    L"магазин", L"рынок", L"компания", L"команда", L"группа", L"отдел", L"офис", L"проект", L"проекты", L"проекта",
    L"рука", L"руки", L"голова", L"глаза", L"лицо", L"голос", L"сердце", L"здоровье", L"жизнь", L"жизни",
    L"вода", L"воды", L"еда", L"кофе", L"чай", L"хлеб", L"завтрак", L"обед", L"ужин", L"погода",
    L"солнце", L"дождь", L"снег", L"ветер", L"тепло", L"холодно", L"дорога", L"машина", L"поезд", L"самолет",
    L"автобус", L"метро", L"такси", L"билет", L"отель", L"отпуск", L"поездка", L"путь", L"карта", L"адрес",

    // Common adjectives & adverbs
    L"новый", L"новая", L"новое", L"новые", L"старый", L"старая", L"старое", L"большой", L"большая", L"большое",
    L"больше", L"маленький", L"маленькая", L"меньше", L"высокий", L"низкий", L"длинный", L"короткий", L"широкий", L"узкий",
    L"хороший", L"хорошая", L"хорошее", L"лучший", L"лучше", L"плохой", L"хуже", L"главный", L"главная", L"главное",
    L"важный", L"важная", L"важное", L"важно", L"нужный", L"нужная", L"нужное", L"простой", L"простая", L"простое",
    L"сложный", L"сложная", L"сложно", L"трудный", L"легкий", L"лёгкий", L"легко", L"быстрый", L"быстрая", L"быстрое",
    L"медленный", L"точный", L"точная", L"точное", L"правильный", L"правильная", L"правильно", L"неправильно", L"ошибочный", L"полезный",
    L"удобный", L"удобно", L"понятный", L"понятная", L"интересный", L"интересно", L"красивый", L"красиво", L"приятный", L"приятно",
    L"разный", L"разные", L"одинаковый", L"похожий", L"другой", L"другая", L"другое", L"другие", L"следующий", L"предыдущий",
    L"последний", L"первый", L"второй", L"третий", L"четвертый", L"пятый", L"каждый", L"любой", L"любая", L"любое",
    L"целый", L"полный", L"полностью", L"частично", L"готов", L"готова", L"готово", L"свободный", L"занят", L"открытый",
    L"закрытый", L"бесплатный", L"дорогой", L"дешевый", L"свежий", L"чистый", L"светлый", L"темный", L"тёмный", L"белый",
    L"черный", L"чёрный", L"красный", L"синий", L"зеленый", L"зелёный", L"желтый", L"серый", L"основной", L"дополнительный",

    // Tech, software, UI & communication vocabulary
    L"компьютер", L"ноутбук", L"телефон", L"смартфон", L"клавиатура", L"мышь", L"монитор", L"экран", L"окно", L"окна",
    L"кнопка", L"меню", L"список", L"панель", L"вкладка", L"поле", L"форма", L"курсор", L"иконка", L"значок",
    L"программа", L"программы", L"приложение", L"приложения", L"система", L"системы", L"сервис", L"сервер", L"сайт", L"портал",
    L"интернет", L"сеть", L"связь", L"доступ", L"пароль", L"логин", L"аккаунт", L"профиль", L"пользователь", L"пользователя",
    L"настройка", L"настройки", L"параметр", L"параметры", L"режим", L"функция", L"функции", L"возможность", L"поддержка", L"помощь",
    L"файл", L"файлы", L"папка", L"папки", L"каталог", L"диск", L"память", L"процессор", L"данные", L"база",
    L"код", L"скрипт", L"модуль", L"класс", L"метод", L"объект", L"строка", L"массив", L"словарь", L"буфер",
    L"ошибка", L"ошибки", L"проблема", L"сбой", L"проверка", L"тест", L"тесты", L"отладка", L"сборка", L"релиз",
    L"версия", L"обновление", L"установка", L"удаление", L"запуск", L"остановка", L"перезагрузка", L"сохранение", L"загрузка", L"выгрузка",
    L"поиск", L"фильтр", L"сортировка", L"копирование", L"вставка", L"вырезание", L"отмена", L"повтор", L"печать", L"экспорт",
    L"импорт", L"отправка", L"получение", L"раскладка", L"язык", L"переключение", L"автоисправление", L"подсказка", L"подсказки", L"автопробел",
    L"пробел", L"буква", L"заглавная", L"строчная", L"слово", L"предложение", L"абзац", L"запятая", L"точка", L"символ",
    L"горячая", L"клавиша", L"комбинация", L"нажатие", L"удержание", L"клик", L"выделение", L"фрагмент", L"перевод", L"конвертация",

    // Useful verbs & forms
    L"нужен", L"нужна", L"нужно", L"нужны", L"помоги", L"помогите", L"помочь", L"поможет", L"подскажи", L"подскажите",
    L"покажи", L"покажите", L"показать", L"расскажи", L"расскажите", L"объясни", L"объясните", L"проверь", L"проверьте", L"проверить",
    L"исправь", L"исправьте", L"исправить", L"добавь", L"добавьте", L"добавить", L"удали", L"удалите", L"удалить", L"измени",
    L"измените", L"изменить", L"обнови", L"обновите", L"обновить", L"скачай", L"скачать", L"установи", L"установить", L"открой",
    L"откройте", L"открыть", L"закрой", L"закройте", L"закрыть", L"включи", L"включите", L"включить", L"выключи", L"выключить",
    L"нажми", L"нажмите", L"нажать", L"выбери", L"выберите", L"выбрать", L"введи", L"введите", L"ввести", L"отправь",
    L"отправить", L"пришли", L"прислать", L"сохрани", L"сохранить", L"найди", L"найти", L"подожди", L"подождите", L"подождать",
    L"напиши", L"напишите", L"позвони", L"позвонить", L"купи", L"купить", L"возьми", L"взять", L"отдай", L"отдать",
    L"принеси", L"принести", L"положи", L"положить", L"поставь", L"поставить", L"убери", L"убрать", L"забудь", L"забыть",
    L"помню", L"помнишь", L"помнить", L"понимаю", L"понимаешь", L"понимает", L"понял", L"поняла", L"понять", L"согласен",
    L"согласна", L"нравится", L"люблю", L"любит", L"хочется", L"кажется", L"получится", L"получилось", L"вышло", L"удалось",
    L"оказалось", L"случилось", L"произошло", L"началось", L"закончилось", L"осталось", L"хватит", L"стоит", L"значит", L"выглядит",
    L"работает", L"помогает", L"требует", L"содержит", L"показывает", L"использует", L"создает", L"удаляет", L"меняет", L"проверяет",

    // Additional high-value completions & prefixes
    L"приветливый", L"привычка", L"привести", L"примерно", L"приложение", L"причина", L"приятно", L"прогресс", L"проверка", L"проблема",
    L"программирование", L"программист", L"продолжение", L"продолжить", L"продукт", L"производительность", L"происходит", L"просмотр", L"просто", L"просьба",
    L"сегодняшний", L"секрет", L"семейный", L"семинар", L"сертификат", L"серьезно", L"сигнал", L"сильный", L"симпатичный", L"ситуация",
    L"скачать", L"сколько", L"скорость", L"следующий", L"слишком", L"словарь", L"сложно", L"случайно", L"слушать", L"слышно",
    L"сначала", L"собираюсь", L"собрание", L"совершенно", L"совет", L"современный", L"совсем", L"согласие", L"создать", L"сообщить",
    L"соответственно", L"состояние", L"сохранить", L"спать", L"специально", L"список", L"спокойно", L"способ", L"справа", L"сразу",
    L"средний", L"ссылка", L"стабильно", L"стандарт", L"стараюсь", L"статья", L"стоимость", L"страница", L"странно", L"структура",
    L"суббота", L"воскресенье", L"понедельник", L"вторник", L"среда", L"четверг", L"пятница", L"январь", L"февраль", L"март",
    L"апрель", L"июнь", L"июль", L"август", L"сентябрь", L"октябрь", L"ноябрь", L"декабрь", L"счастье", L"удача",
    L"удачи", L"успех", L"успехов", L"уверен", L"уверена", L"уведомление", L"удивительно", L"удобно", L"удовольствие", L"улучшить",
    L"управлять", L"управление", L"уровень", L"условие", L"успеть", L"устроить", L"утро", L"учиться", L"учеба", L"учёба",
    L"факт", L"фантастика", L"формат", L"фотография", L"фраза", L"характер", L"хватает", L"хотелось", L"цель", L"центр",
    L"часто", L"часть", L"честный", L"честно", L"четко", L"чётко", L"чувство", L"чувствовать", L"чудесно", L"чуть",
    L"шаг", L"шанс", L"широкий", L"шрифт", L"экран", L"элемент", L"эффект", L"эффективно", L"юмор", L"явление"
};

inline constexpr size_t kRussianFreqCount = sizeof(kRussianFreqWords) / sizeof(kRussianFreqWords[0]);

// Frequency-ordered English vocabulary (most common words first for predictive ranking).
inline constexpr const wchar_t* const kEnglishFreqWords[] = {
    // High-frequency core words
    L"the", L"and", L"that", L"have", L"for", L"not", L"with", L"you", L"this", L"but",
    L"his", L"from", L"they", L"say", L"her", L"she", L"will", L"one", L"all", L"would",
    L"there", L"their", L"what", L"out", L"about", L"who", L"get", L"which", L"when", L"make",
    L"can", L"like", L"time", L"just", L"him", L"know", L"take", L"people", L"into", L"year",
    L"your", L"good", L"some", L"could", L"them", L"see", L"other", L"than", L"then", L"now",
    L"look", L"only", L"come", L"its", L"over", L"think", L"also", L"back", L"after", L"use",
    L"two", L"how", L"our", L"work", L"first", L"well", L"way", L"even", L"new", L"want",
    L"because", L"any", L"these", L"give", L"day", L"most", L"hello", L"please", L"thank", L"thanks",
    L"sorry", L"welcome", L"sure", L"okay", L"right", L"great", L"best", L"better", L"very", L"much",
    L"more", L"many", L"really", L"actually", L"always", L"never", L"often", L"sometimes", L"usually", L"already",
    L"still", L"again", L"before", L"while", L"during", L"through", L"between", L"around", L"without", L"within",
    L"though", L"although", L"however", L"therefore", L"maybe", L"perhaps", L"probably", L"definitely", L"certainly", L"especially",

    // Everyday nouns, verbs & adjectives
    L"help", L"need", L"help", L"keep", L"let", L"begin", L"seem", L"talk", L"turn", L"start",
    L"might", L"show", L"hear", L"play", L"run", L"move", L"live", L"believe", L"hold", L"bring",
    L"happen", L"write", L"provide", L"sit", L"stand", L"lose", L"pay", L"meet", L"include", L"continue",
    L"set", L"learn", L"change", L"lead", L"understand", L"watch", L"follow", L"stop", L"create", L"speak",
    L"read", L"allow", L"add", L"spend", L"grow", L"open", L"walk", L"win", L"offer", L"remember",
    L"love", L"consider", L"appear", L"buy", L"wait", L"serve", L"send", L"expect", L"build", L"stay",
    L"fall", L"cut", L"reach", L"remain", L"suggest", L"raise", L"pass", L"sell", L"require", L"report",
    L"decide", L"pull", L"return", L"explain", L"hope", L"develop", L"carry", L"break", L"receive", L"agree",
    L"support", L"produce", L"eat", L"cover", L"catch", L"draw", L"choose", L"check", L"try", L"ask",
    L"tell", L"call", L"feel", L"find", L"leave", L"put", L"mean", L"become", L"world", L"life",
    L"hand", L"part", L"child", L"eye", L"woman", L"place", L"week", L"case", L"point", L"government",
    L"company", L"number", L"group", L"problem", L"fact", L"home", L"water", L"room", L"mother", L"area",
    L"money", L"story", L"month", L"lot", L"study", L"book", L"word", L"business", L"issue", L"side",
    L"kind", L"head", L"house", L"service", L"friend", L"father", L"power", L"hour", L"game", L"line",
    L"end", L"member", L"law", L"car", L"city", L"community", L"name", L"president", L"team", L"minute",
    L"idea", L"kid", L"body", L"information", L"nothing", L"ago", L"question", L"answer", L"reason", L"result",
    L"morning", L"evening", L"night", L"today", L"tomorrow", L"yesterday", L"weekend", L"holiday", L"family", L"person",
    L"people", L"thing", L"things", L"something", L"anything", L"everything", L"someone", L"anyone", L"everyone", L"nobody",
    L"different", L"important", L"possible", L"impossible", L"available", L"necessary", L"interesting", L"beautiful", L"wonderful", L"amazing",
    L"simple", L"easy", L"hard", L"difficult", L"quick", L"quickly", L"fast", L"slow", L"slowly", L"clear",
    L"clearly", L"clean", L"small", L"large", L"big", L"long", L"short", L"high", L"low", L"early",
    L"late", L"young", L"old", L"right", L"wrong", L"true", L"false", L"real", L"really", L"full",
    L"empty", L"ready", L"free", L"busy", L"happy", L"glad", L"nice", L"fine", L"cool", L"awesome",

    // Tech, dev, productivity & keyboard/autocorrect domain
    L"program", L"project", L"software", L"system", L"computer", L"laptop", L"keyboard", L"mouse", L"screen", L"window",
    L"windows", L"display", L"monitor", L"button", L"menu", L"panel", L"dialog", L"popup", L"cursor", L"caret",
    L"icon", L"theme", L"dark", L"light", L"color", L"font", L"size", L"layout", L"design", L"style",
    L"settings", L"config", L"configuration", L"option", L"options", L"feature", L"features", L"function", L"method", L"class",
    L"struct", L"object", L"string", L"number", L"boolean", L"array", L"vector", L"list", L"table", L"dictionary",
    L"buffer", L"memory", L"cache", L"thread", L"process", L"service", L"server", L"client", L"request", L"response",
    L"network", L"internet", L"website", L"browser", L"search", L"filter", L"sort", L"select", L"selection", L"copy",
    L"paste", L"delete", L"remove", L"insert", L"update", L"upgrade", L"install", L"uninstall", L"download", L"upload",
    L"build", L"compile", L"debug", L"release", L"version", L"error", L"warning", L"issue", L"fix", L"patch",
    L"test", L"testing", L"check", L"verify", L"validation", L"input", L"output", L"file", L"files", L"folder",
    L"directory", L"path", L"document", L"documents", L"message", L"messages", L"email", L"address", L"password", L"account",
    L"profile", L"user", L"users", L"admin", L"access", L"security", L"privacy", L"backup", L"restore", L"save",
    L"export", L"import", L"print", L"share", L"connect", L"connection", L"status", L"active", L"paused", L"enable",
    L"disable", L"enabled", L"disabled", L"switch", L"toggle", L"hotkey", L"shortcut", L"key", L"space", L"enter",
    L"backspace", L"escape", L"control", L"shift", L"capslock", L"autocorrect", L"autocomplete", L"suggestion", L"suggestions", L"predict",
    L"prediction", L"spelling", L"spellcheck", L"grammar", L"punctuation", L"capitalize", L"sentence", L"paragraph", L"character", L"symbol",
    L"language", L"english", L"russian", L"translate", L"translation", L"convert", L"conversion", L"replace", L"replacement", L"feedback",

    // Days, months, common business & conversation
    L"monday", L"tuesday", L"wednesday", L"thursday", L"friday", L"saturday", L"sunday", L"january", L"february", L"march",
    L"april", L"june", L"july", L"august", L"september", L"october", L"november", L"december", L"meeting", L"schedule",
    L"calendar", L"deadline", L"progress", L"summary", L"review", L"comment", L"comments", L"notes", L"details", L"example",
    L"examples", L"experience", L"knowledge", L"solution", L"solutions", L"performance", L"quality", L"standard", L"structure", L"pattern",
    L"patterns", L"architecture", L"interface", L"component", L"components", L"module", L"modules", L"library", L"framework", L"platform",
    L"application", L"applications", L"desktop", L"mobile", L"android", L"iphone", L"tablet", L"device", L"devices", L"hardware",
    L"battery", L"camera", L"audio", L"video", L"music", L"photo", L"picture", L"image", L"images", L"graphics",
    L"animation", L"smooth", L"instant", L"fast", L"lightweight", L"portable", L"native", L"modern", L"classic", L"custom",
    L"default", L"automatic", L"automatically", L"manual", L"manually", L"currently", L"recently", L"immediately", L"correctly", L"successfully",
    L"already", L"together", L"separate", L"separately", L"another", L"several", L"various", L"similar", L"opposite", L"complete",
    L"completely", L"partially", L"original", L"previous", L"current", L"future", L"present", L"perfect", L"actually", L"basically",
    L"literally", L"seriously", L"honestly", L"obviously", L"apparently", L"fortunately", L"unfortunately", L"congratulations", L"celebrate", L"birthday",
    L"coffee", L"breakfast", L"lunch", L"dinner", L"weather", L"sunny", L"cloudy", L"rainy", L"travel", L"flight",
    L"ticket", L"hotel", L"station", L"street", L"building", L"office", L"school", L"university", L"college", L"hospital",
    L"doctor", L"health", L"healthy", L"exercise", L"sport", L"music", L"movie", L"cinema", L"concert", L"restaurant"
};

inline constexpr size_t kEnglishFreqCount = sizeof(kEnglishFreqWords) / sizeof(kEnglishFreqWords[0]);

} // namespace Core::Lexicon
