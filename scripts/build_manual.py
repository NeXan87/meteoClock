# -*- coding: utf-8 -*-
"""Генератор руководства по эксплуатации метеочасов (meteoClock) в формате docx.

Запуск из корня репозитория:  python scripts/build_manual.py
Результат:                    docs/руководство_по_эксплуатации.docx
"""
import os

from docx import Document
from docx.enum.table import WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.opc.constants import RELATIONSHIP_TYPE as RT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOC_PATH = os.path.join(ROOT, "docs", "руководство_по_эксплуатации.docx")
PHOTO_PATH = os.path.join(ROOT, "media", "photo.jpg")  # фото на титульный лист, если есть

doc = Document()

# --- стили документа: Calibri, чёрные заголовки ---
normal = doc.styles["Normal"]
normal.font.name = "Calibri"
normal.font.size = Pt(11)
normal.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")
normal.paragraph_format.line_spacing = 1.0
for name, size in (("Heading 1", 18), ("Heading 2", 15), ("Heading 3", 13)):
    style = doc.styles[name]
    style.font.name = "Calibri"
    style.font.size = Pt(size)
    style.font.color.rgb = RGBColor(0, 0, 0)
    style.element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")
doc.styles["Heading 2"].paragraph_format.space_after = Pt(6)  # интервал под заголовками разделов
doc.styles["Heading 3"].paragraph_format.space_after = Pt(6)  # интервал под подразделами

# --- поля страницы: верхнее 2 см, левое 3 см, правое 1,5 см, нижнее 2 см ---
section = doc.sections[0]
section.top_margin = Cm(2)
section.left_margin = Cm(3)
section.right_margin = Cm(1.5)
section.bottom_margin = Cm(2)

# --- нумерация страниц: поле PAGE внизу по центру; титульный лист без номера ---
section.different_first_page_header_footer = True
footer_par = section.footer.paragraphs[0]
footer_par.alignment = WD_ALIGN_PARAGRAPH.CENTER
page_run = footer_par.add_run()
fld_begin = OxmlElement("w:fldChar")
fld_begin.set(qn("w:fldCharType"), "begin")
instr = OxmlElement("w:instrText")
instr.set(qn("xml:space"), "preserve")
instr.text = "PAGE"
fld_end = OxmlElement("w:fldChar")
fld_end.set(qn("w:fldCharType"), "end")
page_run._r.append(fld_begin)
page_run._r.append(instr)
page_run._r.append(fld_end)


def h(text, level=1):
    # level 1 — раздел (Heading 2), level 2 — подраздел (Heading 3);
    # Heading 1 зарезервирован за заголовком на титульном листе
    doc.add_heading(text, level + 1)


def p(text="", bold=False, center=False, size=None):
    par = doc.add_paragraph()
    par.paragraph_format.space_before = Pt(10)
    par.paragraph_format.space_after = Pt(10)
    if center:
        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
    else:
        par.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY  # по ширине; таблицы p() не используют
    run = par.add_run(text)
    run.bold = bold
    if size is not None:
        run.font.size = Pt(size)
    return par


def hyperlink(par, url, text):
    """Добавляет в абзац кликабельную ссылку (в python-docx нет прямого API)."""
    r_id = par.part.relate_to(url, RT.HYPERLINK, is_external=True)
    link = OxmlElement("w:hyperlink")
    link.set(qn("r:id"), r_id)
    run = OxmlElement("w:r")
    r_pr = OxmlElement("w:rPr")
    color = OxmlElement("w:color")
    color.set(qn("w:val"), "0563C1")
    underline = OxmlElement("w:u")
    underline.set(qn("w:val"), "single")
    r_pr.append(color)
    r_pr.append(underline)
    run.append(r_pr)
    text_el = OxmlElement("w:t")
    text_el.set(qn("xml:space"), "preserve")
    text_el.text = text
    run.append(text_el)
    link.append(run)
    par._p.append(link)
    return par


def set_cell_margins(t, top, left, bottom, right):
    """Поля ячеек таблицы в dxa (двадцатых пункта); прямого API в python-docx нет."""
    tbl_pr = t._tbl.tblPr
    cell_mar = OxmlElement("w:tblCellMar")
    for tag, value in (("top", top), ("left", left), ("bottom", bottom), ("right", right)):
        side = OxmlElement("w:" + tag)
        side.set(qn("w:w"), str(value))
        side.set(qn("w:type"), "dxa")
        cell_mar.append(side)
    look = tbl_pr.find(qn("w:tblLook"))
    if look is not None:
        look.addprevious(cell_mar)  # порядок дочерних tblPr: tblCellMar до tblLook
    else:
        tbl_pr.append(cell_mar)


def set_table_width_100(t):
    """Ширина таблицы 100% рабочей области (w:tblW pct 5000); прямого API в python-docx нет."""
    tbl_pr = t._tbl.tblPr
    tbl_w = tbl_pr.find(qn("w:tblW"))
    if tbl_w is None:
        tbl_w = OxmlElement("w:tblW")
        anchor = None  # порядок дочерних tblPr: tblW до tblLayout/tblCellMar/tblLook
        for tag in ("w:tblLayout", "w:tblCellMar", "w:tblLook"):
            anchor = tbl_pr.find(qn(tag))
            if anchor is not None:
                break
        if anchor is not None:
            anchor.addprevious(tbl_w)
        else:
            tbl_pr.append(tbl_w)
    tbl_w.set(qn("w:w"), "5000")  # 5000 пятидесятых процента = 100 %
    tbl_w.set(qn("w:type"), "pct")


def bullets(items):
    for item in items:
        par = doc.add_paragraph(item, style="List Bullet")
        par.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        par.paragraph_format.space_before = Pt(10)
        par.paragraph_format.space_after = Pt(10)


def numbered(items):
    for item in items:
        par = doc.add_paragraph(item, style="List Number")
        par.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        par.paragraph_format.space_before = Pt(10)
        par.paragraph_format.space_after = Pt(10)


def table(headers, rows, widths_cm=None, center_cols=None):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    set_table_width_100(t)  # ширина таблицы — 100% рабочей области
    # поля ячеек: верх/низ 0,1 см (57 dxa), слева/справа — штатные Word 108 dxa
    set_cell_margins(t, 57, 108, 57, 108)
    for i, txt in enumerate(headers):
        cell = t.rows[0].cells[i]
        cell.text = str(txt)
        cell.paragraphs[0].runs[0].bold = True
        cell.paragraphs[0].alignment = WD_ALIGN_PARAGRAPH.CENTER  # заголовки по центру горизонтали
    for row in rows:
        cells = t.add_row().cells
        for i, txt in enumerate(row):
            cells[i].text = str(txt)
    for row in t.rows:
        for cell in row.cells:
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
            for par in cell.paragraphs:
                par.paragraph_format.space_before = Pt(0)
                par.paragraph_format.space_after = Pt(0)
    if center_cols:  # тело: перечисленные колонки — горизонтально по центру
        for row in t.rows[1:]:
            for i, cell in enumerate(row.cells):
                if i in center_cols:
                    for par in cell.paragraphs:
                        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
    if widths_cm:
        # фиксированные ширины колонок, см (autofit off → tblLayout fixed)
        t.autofit = False
        for i, width in enumerate(widths_cm):
            t.columns[i].width = Cm(width)
        for row in t.rows:
            for i, width in enumerate(widths_cm):
                row.cells[i].width = Cm(width)
    return t


# --- титульный лист ---
title = doc.add_heading("Метеочасы на базе Arduino Nano", 1)
title.alignment = WD_ALIGN_PARAGRAPH.CENTER
title.runs[0].font.size = Pt(22)
p("Руководство по эксплуатации", bold=True, center=True, size=16)
link_par = p(center=True)
hyperlink(link_par, "https://github.com/NeXan87/meteoClock",
          "github.com/NeXan87/meteoClock")
# --- фото изделия (необязательное): 100% ширины рабочей области ---
if os.path.exists(PHOTO_PATH):
    img_par = p(center=True)
    img_par.add_run().add_picture(
        PHOTO_PATH, width=section.page_width - section.left_margin - section.right_margin)
doc.add_page_break()

# --- 1 Описание и работа ---
h("1 Описание и работа")
h("1.1 Назначение", 2)
p("Метеочасы показывают время и дату, температуру и влажность воздуха, "
  "атмосферное давление, концентрацию углекислого газа (CO₂) и вероятность "
  "осадков, строят графики за час и за сутки и подсвечивают состояние цветным "
  "индикатором. Изделие предназначено для использования в помещении.")
h("1.2 Технические характеристики", 2)
table(
    ["Параметр", "Значение"],
    [
        ("Питание", "5 В постоянного тока"),
        ("Экран", "жидкокристаллический, 4 строки по 20 символов"),
        ("Температура, влажность, давление", "датчик BME280"),
        ("Концентрация CO₂", "датчик MH-Z19B или MH-Z19C, диапазон 400–5000 ppm"),
        ("Часы", "модуль DS3231 с собственной батарейкой"),
        ("Единицы давления", "мм рт. ст."),
        ("Обновление показаний", "каждые 10 с"),
        ("Органы управления", "одна сенсорная кнопка"),
        ("Индикация", "трёхцветный светодиод"),
        ("Автояркость", "по датчику освещённости, режимы «день» и «ночь»"),
    ],
    widths_cm=(6.5, 10.59),
)
h("1.3 Экран в режиме часов", 2)
p("С обычными цифрами на экране одновременно выводятся время, дата, "
  "температура, влажность, CO₂, давление (буква m) и вероятность осадков.")
p("С крупными цифрами время занимает всю высоту экрана, а справа выводятся "
  "температура, влажность, CO₂ и давление. Дата и осадки в этом виде скрыты.")
p("Прочерки вместо значения означают, что данных от датчика нет. Бегущие "
  "прочерки на месте CO₂ — датчик прогревается (10 минут после включения).")
h("1.4 Световой индикатор", 2)
p("Индикатор следит за одним параметром, выбранным в меню «РЕЖИМ СВЕТОДИОДА». "
  "Заводская настройка — CO₂.")
table(
    ["Параметр", "Зелёный", "Оранжевый", "Синий", "Красный", "Мигает"],
    [
        ("CO₂, ppm", "ниже 800", "800–1199", "—", "от 1200", "от 1500"),
        ("Температура, °C (целая часть)", "21–25", "—", "ниже 21 или 26–27", "от 28", "от 35"),
        ("Влажность, %", "31–90", "—", "21–30 или выше 90", "20 и ниже", "15 и ниже"),
        ("Осадки, %", "20 и ниже", "—", "21–74", "от 75", "не мигает"),
    ],
    widths_cm=(4.19, 2.5, 2.6, 3.7, 2.05, 2.05),
    center_cols=(1, 2, 3, 4, 5),
)

# --- 2 Использование по назначению ---
h("2 Использование по назначению")
h("2.1 Первое включение", 2)
numbered([
    "Подключите блок питания 5 В. Не касайтесь сенсорной кнопки в момент включения.",
    "Установите время и дату (п. 2.6).",
    "В меню задайте высоту над уровнем моря — она нужна для прогноза осадков.",
    "Выберите в меню пункт «СОХРАНИТЬ».",
    "Подождите 10 минут, пока прогреется датчик CO₂. Первый прогноз осадков "
    "появится примерно через 3 часа, до этого выводится 0 %.",
])
h("2.2 Управление кнопкой", 2)
table(
    ["Где", "Один клик", "Двойной клик", "Тройной клик", "Удержание"],
    [
        ("Режим часов", "следующий крупный показатель", "графики", "меню настроек",
         "крупные или обычные цифры"),
        ("График", "следующий график", "автомасштаб вкл/выкл", "—", "в режим часов"),
        ("Меню и настройки", "вперёд", "назад", "—", "выбрать или вернуться"),
        ("Время и дата", "+1", "−1", "сохранить", "следующее поле"),
    ],
    widths_cm=(3.5, 3.6, 3.4, 3.0, 3.59),
)
p("Удержание — касание дольше 0,5 с. Серия кликов засчитывается после паузы "
  "0,8 с, поэтому между отдельными кликами выдерживайте паузу.")
h("2.3 Крупные показатели", 2)
p("Одиночный клик в режиме часов по кругу выводит крупно: время → температуру → "
  "влажность → давление → CO₂. Пока датчик CO₂ прогревается или не отвечает, "
  "этот показатель пропускается. Чтобы выбранный показатель сохранился после "
  "отключения питания, выберите в меню «СОХРАНИТЬ».")
h("2.4 Графики", 2)
p("Двойной клик в режиме часов открывает первый включённый график. Одиночный "
  "клик листает их по порядку: CO₂, влажность, температура, давление (за час и "
  "за сутки), осадки (за сутки), затем снова режим часов.")
p("Справа выводятся максимум, последнее записанное значение и минимум. Метка hr "
  "означает график за час, da — за сутки. Стрелка сверху у оси — автомасштаб, "
  "снизу — фиксированная шкала.")
table(
    ["График", "Фиксированная шкала"],
    [
        ("CO₂", "400–2000 ppm"),
        ("Влажность", "0–100 %"),
        ("Температура", "15–35 °C"),
        ("Давление", "720–760 мм рт. ст."),
        ("Осадки", "0–100 %"),
    ],
    widths_cm=(6.5, 10.59),
)
p("Открытый график сам не обновляется: чтобы увидеть новые точки, откройте его "
  "заново. История не сохраняется при отключении питания.")
h("2.5 Меню настроек", 2)
p("Вход — тройной клик в режиме часов. Клик и двойной клик листают пункты, "
  "удержание открывает пункт. В открытом пункте кликами меняется значение, "
  "удержание возвращает в меню.")
table(
    ["Пункт меню", "Назначение", "Значения", "Заводское"],
    [
        ("ЯРК.СВЕТОДИОДА: ДЕНЬ / НОЧЬ", "яркость индикатора", "0–100 %, шаг 5", "100 / 0 %"),
        ("ЯРК.ЭКРАНА: ДЕНЬ / НОЧЬ", "яркость подсветки", "5–100 %, шаг 5", "100 / 5 %"),
        ("НОЧНОЙ РЕЖИМ", "порог освещённости: чем больше, тем раньше включается ночь",
         "10–500, шаг 10", "250"),
        ("РЕЖИМ СВЕТОДИОДА", "за чем следит индикатор",
         "CO₂, влажность, температура, осадки", "CO₂"),
        ("ВРЕМЯ / ДАТА", "установка часов", "п. 2.6", "—"),
        ("ВЫСОТА НАД УР. МОРЯ", "для прогноза осадков", "0–1000 м, шаг 10", "10 м"),
        ("КОРРЕКЦИЯ ТЕМПЕРАТ.", "поправка на нагрев внутри корпуса",
         "−9,0…+9,0 °C, шаг 0,5", "−5,0 °C"),
        ("НАСТРОЙКИ ГРАФИКОВ", "показывать или скрыть каждый график", "вкл / откл",
         "все включены"),
        ("КАЛИБРОВКА CO2", "автокалибровка датчика (п. 2.7)", "ДА / НЕТ", "—"),
        ("СБРОС НАСТРОЕК", "возврат к заводским значениям", "ДА / НЕТ", "—"),
        ("СОХРАНИТЬ", "записать настройки и выйти", "—", "—"),
        ("ВЫХОД", "выйти без сохранения", "—", "—"),
    ],
    widths_cm=(4.6, 5.2, 4.29, 3.0),
)
p("Дневная яркость не может быть ниже ночной. Через 15 с бездействия меню "
  "закрывается без сохранения.")
p("«ВЫХОД» и выход по бездействию не отменяют уже сделанный выбор режима "
  "светодиода и видимости графиков: до отключения питания он действует.")
p("Сброс настроек: откройте «СБРОС НАСТРОЕК», кликом выберите «ДА», удержите "
  "кнопку, затем выполните пункт «СОХРАНИТЬ». Время и дата не сбрасываются.")

h("2.6 Настройка времени и даты", 2)
bullets([
    "Вход — пункт меню «ВРЕМЯ / ДАТА».",
    "Клик увеличивает мигающее значение, двойной клик уменьшает.",
    "Удержание переходит к следующему полю: часы → минуты → день → месяц → год.",
    "Тройной клик сохраняет время и дату; секунды обнуляются.",
    "Через 15 с бездействия настройка закрывается без сохранения.",
])
h("2.7 Калибровка датчика CO₂", 2)
p("Внимание: в текущей версии прошивки пункт «КАЛИБРОВКА CO2» не корректирует "
  "показания. Автокалибровка включается на 30 минут, а датчику для неё нужны "
  "сутки, хотя на экране появляется «ГОТОВО».", bold=True)
p("Ручную калибровку нуля выполняет специалист при открытом корпусе: выдержать "
  "включённый датчик не меньше 20 минут на свежем воздухе, затем замкнуть вывод "
  "HD датчика на GND более чем на 7 секунд. В душном помещении калибровать "
  "нельзя.")

# --- 3 Техническое обслуживание ---
h("3 Техническое обслуживание")
bullets([
    "Протирать корпус и экран мягкой сухой тканью при отключённом питании, не "
    "допуская попадания жидкости внутрь.",
    "Не закрывать доступ воздуха к датчикам.",
    "При потере времени после отключения питания заменить батарейку модуля часов "
    "и установить время заново.",
])

# --- 4 Меры безопасности ---
h("4 Меры безопасности")
bullets([
    "Подключать изделие только к источнику постоянного тока 5 В; превышение "
    "напряжения может вывести изделие из строя.",
    "Перед вскрытием корпуса и работами внутри отключить блок питания.",
    "Не эксплуатировать изделие в условиях повышенной влажности и конденсата.",
])

# --- 5 Возможные неисправности и способы устранения ---
h("5 Возможные неисправности и способы устранения")
table(
    ["Проявление", "Вероятная причина", "Действие"],
    [
        ("Экран не светится", "нет питания; минимальная ночная яркость",
         "проверить блок питания; осветить датчик освещённости"),
        ("Текст на экране бледный или не виден", "не настроен контраст",
         "отрегулировать подстроечный резистор на плате экрана"),
        ("Прочерки вместо температуры, влажности и давления", "нет связи с BME280",
         "проверить подключение и адрес датчика"),
        ("Бегущие прочерки CO₂ дольше 10 минут", "датчик CO₂ не отвечает",
         "проверить питание и подключение датчика"),
        ("Разделитель часов горит и не мигает", "нет связи с модулем часов",
         "проверить подключение модуля часов"),
        ("Время сбилось после отключения питания", "разряжена батарейка модуля часов",
         "заменить батарейку, установить время (п. 2.6)"),
        ("Вместо одного клика срабатывает двойной", "клики слишком частые",
         "делать паузу не меньше 0,8 с"),
        ("Кнопка работает наоборот", "кнопки касались в момент включения",
         "выключить и включить, не касаясь кнопки"),
        ("Нули на графиках", "история ещё не набрана",
         "подождать час (сутки для суточных графиков)"),
        ("Показания CO₂ явно завышены или занижены", "смещение нуля датчика",
         "выполнить ручную калибровку (п. 2.7)"),
    ],
    widths_cm=(6.0, 4.8, 6.29),
)

# --- 6 Хранение ---
h("6 Хранение")
p("Хранить изделие в сухих отапливаемых помещениях без паров кислот и щелочей.")

# --- сохранение ---
os.makedirs(os.path.dirname(DOC_PATH), exist_ok=True)
doc.save(DOC_PATH)
print("OK:", DOC_PATH, "-", os.path.getsize(DOC_PATH), "bytes")

