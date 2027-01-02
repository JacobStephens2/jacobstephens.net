// Open /projects/ and run this check in the browser console.
const title = document.querySelector('main li > a[href="https://games.stephens.page/"]');
const excerpt = title.closest('li').querySelector('.project-description');
if (!(parseFloat(getComputedStyle(title).fontSize) > parseFloat(getComputedStyle(excerpt).fontSize))) {
  throw new Error('The project title must be larger than its excerpt');
}
