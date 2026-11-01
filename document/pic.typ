#let use-images = false

#let pic(path, width: 30%) = if use-images {
  image(path, width: width)
} else {
  rect(width: width, height: 4cm, stroke: 0.5pt)[
    #align(center + horizon)[#raw(path)]
  ]
}
