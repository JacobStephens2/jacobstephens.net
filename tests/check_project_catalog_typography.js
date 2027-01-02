// Open /projects/ and run this check in the browser console.
{
  const projects = document.querySelectorAll('main .project-gallery > li');
  if (!projects.length) throw new Error('Missing project gallery');
  for (const project of projects) {
    const title = project.querySelector(':scope > a');
    const excerpt = project.querySelector('.project-description');
    if (!title?.textContent.trim() || !title.querySelector('img[src]') || !excerpt) {
      throw new Error('Expected a linked image and title followed by a project description');
    }
    if (parseFloat(getComputedStyle(title).fontSize) <= parseFloat(getComputedStyle(excerpt).fontSize)) {
      throw new Error(title.textContent.trim() + ' must be larger than its excerpt');
    }
  }
}
