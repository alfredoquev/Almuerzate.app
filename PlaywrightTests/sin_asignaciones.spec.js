import { test, expect } from '@playwright/test';

test('test', async ({ page }) => {
  await page.goto('http://34.68.135.148:6767/');
  await page.getByRole('textbox', { name: 'Usuario' }).click();
  await page.getByRole('textbox', { name: 'Usuario' }).fill('admin01');
  await page.getByRole('textbox', { name: 'Contraseña' }).click();
  await page.getByRole('textbox', { name: 'Contraseña' }).fill('passkey_prueba_admin01');
  await page.getByRole('button', { name: 'Ingresar' }).click();
  await expect(page.locator('#aviso-texto')).toBeVisible();
  await expect(page.locator('#aviso-texto')).toContainText('Aún no tienes comedores asignados.');
});