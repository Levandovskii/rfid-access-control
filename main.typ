#import "@preview/typo-stp:0.2.1": *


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
  "обязательное",
  "Листинг исходного кода",
) <source-code>

#include "document/source-code.typ"

#appendix(
  "обязательное",
  "Ведомость документов",
)

