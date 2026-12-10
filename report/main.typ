#import "@preview/typo-stp:0.2.1": *
#import "document/forms/list-of-documents.typ": lod


#include "document/front-page.typ"
#include "document/assignment-sheet.typ"

#show: template

#outline()

#include "document/introduction.typ"

#include "document/literature-review.typ"

#include "document/device-structure-development.typ"

#include "document/components-selection-justification.typ"

#include "document/electrical-schematic-diagram-development.typ"

#include "document/software-development.typ"

#include "document/conclusion.typ"

#bibliography("sources.yml")

#appendix(
  "обязательное",
  "Структурная схема устройства",
) <structural-scheme>

#appendix(
  "обязательное",
  "Функциональная электрическая схема устройства",
) <functional-scheme>

#appendix(
  "обязательное",
  "Принципиальная электрическая схема устройства",
) <principal-electrical-scheme>

#appendix(
  "обязательное",
  "Перечень элементов принципиальной электрической схемы устройства",
) <element-list>

#appendix(
  "справочное",
  "Дерево проектов",
) <project-tree>

#include "document/project-tree.typ"

#[
  #set page(
    margin: (inside: 3cm, outside: 1.5cm, top: 2cm, bottom: 2cm),
    footer: context {
      let number = counter(page).get().first()
      if calc.odd(number) {
        place(bottom + right, dy: -1cm + 7pt, counter(page).display())
      } else {
        place(bottom + left, dy: -1cm + 7pt, counter(page).display())
      }
    },
  )
  #appendix(
    "обязательное",
    "Листинг исходного кода",
  ) <source-code>

  #include "document/source-code.typ"
]

#appendix(
  "справочное",
  "ER-диаграмма базы данных",
) <db-er>

#figure(
  image("document/images/erd-rfid-access.png", width: 100%),
  caption: [ER-диаграмма базы данных],
) <fig-er>

#appendix(
  "обязательное",
  "Ведомость документов",
) <document-register>

#lod(path("documents.yml"))

