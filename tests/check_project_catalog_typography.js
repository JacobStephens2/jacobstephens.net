// Open /projects/ and run this check in the browser console.
const title = document.querySelector('a[href="https://games.stephens.page/"]');
const text = document.createTreeWalker(title.closest('li'), NodeFilter.SHOW_TEXT);
let excerpt;
while ((excerpt = text.nextNode())) {
  if (excerpt.textContent.includes('A collection of games to browse and play.')) break;
}
if (!(parseFloat(getComputedStyle(title).fontSize) >
      parseFloat(getComputedStyle(excerpt.parentElement).fontSize))) {
  throw new Error('The project title must be larger than its excerpt');
}
