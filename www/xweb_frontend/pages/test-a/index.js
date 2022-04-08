requirejs([], () => {
  console.log('load index.js');

  let ele = document.getElementById('btn');
  ele.addEventListener('click', () => {
    console.log('click', 123);
  }, false);
});
